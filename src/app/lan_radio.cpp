/* app/lan_radio.cpp — members kept in sync over the phone's radios.
 *
 * The author, 2026-10-05: phones in the field must share with no Wi-Fi network
 * in common, and not through a hotspot ("a big waste of data plans and money
 * ... not everyone can easily do hotspot"). So: Wi-Fi Direct between Android
 * phones, and Bluetooth LE ("substantially slower (so a lot more progress bars
 * and such will be needed), however, it would be compatible with an iOS device
 * and android device in the future"), with Reticulum on top.
 *
 * THE LAYERS, and whose each is:
 *   Void Maiz radio.hpp      bytes between nearby devices (BLE GATT, Wi-Fi Direct)
 *   Void Maiz rnsradio.hpp   those bytes as Reticulum interfaces (HDLC pipes, UDP)
 *   Void Palabra Node        Reticulum: announces, encrypted links, Resources
 *   THIS FILE                who is a member, and handing Network's frames over
 *   app/lan_net.cpp          the same `maiz::Network` a LAN link feeds
 *
 * A RADIO LINK IS A LINK. Its `link_io` entry is keyed by the member's
 * fingerprint exactly as a LAN link is, so `Network` cannot tell them apart and
 * a member is carried by one or the other, never both: whichever is up first
 * carries; a radio link that finds the LAN already carrying waits, proven and
 * idle, and takes over the moment the LAN link goes.
 *
 * WHO IS A MEMBER is the room key's, as on the LAN (lan_net.cpp, point 4):
 *   - discovery: each device advertises `room6 + self4` (12 + 8 hex), where
 *     room6 is a keyed hash of the room key nobody outside can compute or
 *     reverse, and self4 is random per run. A device connects only to a peer
 *     whose room6 matches, and only the side with the lower self4 dials (two
 *     dialers would make two streams);
 *   - announces carry {room, fp, user}; links are opened only to members of
 *     the registry, by the lower fingerprint (net_links' rule);
 *   - a link carries no frame until both sides have proven the room key:
 *     "HZP1", then crypto_auth(room key, "hormiga-rns-member|<link>|<fp>"). The
 *     link id is fresh per link, so a proof cannot be replayed onto another.
 * Reticulum encrypts the link itself (forward secret); the proof is ours.
 *
 * ON A DESKTOP there is no radio, so HORMIGA_SIM_RADIO installs Void Maiz's
 * loopback stand-in ("listen:<port>" or "connect:<port>", throttled like LE),
 * which is how two processes on one computer test everything above the radio.
 */
#include "app/plaza_live.hpp"  // the open plaza takes its beacons from this loop
#include "app/lan_internal.hpp"

#include "voidmaiz/radio.hpp"

#if defined(HORMIGA_HAVE_NET) && defined(VOIDMAIZ_RETICULUM)

#include "sync/rns_tcp.hpp"
#include "voidmaiz/rnsradio.hpp"
#include "voidpalabra/reticulum.hpp"

#include <sodium.h>

#include <cstdlib>
#include <ctime>
#include <deque>
#include <fstream>

// stb_image_write's deflate, compiled once in app/app.cpp (STB_IMAGE_WRITE_IMPLEMENTATION)
extern "C" unsigned char* stbi_zlib_compress(unsigned char* data, int data_len, int* out_len, int quality);

namespace fs = std::filesystem;
namespace rns = voidpalabra::reticulum;
using namespace lan_detail;

namespace {

std::string hex(const unsigned char* p, std::size_t n) {
    static const char* d = "0123456789abcdef";
    std::string o;
    for (std::size_t i = 0; i < n; ++i) {
        o += d[p[i] >> 4];
        o += d[p[i] & 15];
    }
    return o;
}

/* The room's discovery tag: 6 bytes nobody without the key can compute. A
 * different context from room_id (the LAN beacon's), so the two never match. */
std::string room6(const std::string& room_key) {
    if (sodium_init() < 0 || room_key.size() != 32) return {};
    unsigned char h[6];
    static const char ctx[] = "hormiga-radio-room";
    crypto_generichash(h, sizeof h, (const unsigned char*)room_key.data(), room_key.size(),
                       (const unsigned char*)ctx, sizeof ctx - 1);
    return hex(h, sizeof h);
}

std::string proof_mac(const std::string& room_key, const std::string& link, const std::string& fp) {
    static_assert(crypto_auth_KEYBYTES == 32, "the room key is the auth key");
    const std::string msg = "hormiga-rns-member|" + link + "|" + fp;
    unsigned char mac[crypto_auth_BYTES];
    crypto_auth(mac, (const unsigned char*)msg.data(), msg.size(), (const unsigned char*)room_key.data());
    return hex(mac, sizeof mac);
}

/* ── ON A PUBLIC NETWORK AN ANNOUNCE NAMES NOBODY (2026-12-07) ─────────────
 * Reticulum announces travel to every node of the network, and the radios'
 * announce ({room, fp, user}) would put a person's name and a stable device
 * id on every public entry point (plans/reticulum-everywhere-2026-12-07.md
 * §3, the gate of Q98). Once a TCP interface is up, the announce carries only
 * {"t": tag}: 8 bytes keyed by the room key and the current hour, so members
 * recognise each other and an outsider sees random bytes that change every
 * hour. Who someone is travels inside the link, after the room is proven. */
long long hour_now() { return (long long)std::time(nullptr) / 3600; }

std::string room_tag(const std::string& room_key, long long hour) {
    if (sodium_init() < 0 || room_key.size() != 32) return {};
    const std::string msg = "hormiga-rns-room|" + std::to_string(hour);
    unsigned char h[8];
    crypto_generichash(h, sizeof h, (const unsigned char*)msg.data(), msg.size(),
                       (const unsigned char*)room_key.data(), room_key.size());
    return hex(h, sizeof h);
}

bool tag_ok(const std::string& tag, const std::string& room_key) {
    const long long h = hour_now();
    for (long long d = -1; d <= 1; ++d) // a clock an hour off either way still meets
        if (!tag.empty() && tag == room_tag(room_key, h + d)) return true;
    return false;
}

/* ── A CHALLENGE BEFORE ANY NAME (2026-12-07) ──────────────────────────────
 * The radios' rule was: both sides send their proof (fingerprint, name,
 * colour, MAC) the moment a link is up. On a public network anyone may open a
 * link to an announced destination, or copy a member's tag into an announce
 * of their own for the rest of the hour, and would be handed a member's name
 * for nothing. So on a link opened for a tag, the opener first sends HZC1: a
 * MAC of the link id under the room key, naming nobody. The other side answers
 * with its full proof only after checking it, and the opener sends its own
 * only after checking that. Someone without the room key learns nothing and is
 * closed after 30 s. Links opened for an old {room, fp, user} announce (an
 * older phone over Bluetooth) keep the old order, so mixed versions still meet. */
std::string challenge_mac(const std::string& room_key, const std::string& link) {
    const std::string msg = "hormiga-rns-challenge|" + link;
    unsigned char mac[crypto_auth_BYTES];
    crypto_auth(mac, (const unsigned char*)msg.data(), msg.size(), (const unsigned char*)room_key.data());
    return hex(mac, sizeof mac);
}

/* Entry points this device dials, and whether it is one: the profile's
 * rns/entry_points.txt (one host:port per line, # comments), plus
 * HORMIGA_RNS_CONNECT (comma separated) and HORMIGA_RNS_LISTEN (a port) for a
 * station and for tests. A device fact, never stored in a database. */
std::vector<std::string> entry_points() {
    std::vector<std::string> out;
    std::ifstream f(hormiga::profile::dir() / "rns" / "entry_points.txt");
    for (std::string line; std::getline(f, line);) {
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
        const auto start = line.find_first_not_of(' ');
        if (start == std::string::npos || line[start] == '#') continue;
        out.push_back(line.substr(start));
    }
    if (const char* e = std::getenv("HORMIGA_RNS_CONNECT")) {
        std::string s = e, cur;
        for (char c : s + ",") {
            if (c == ',') {
                if (!cur.empty()) out.push_back(cur);
                cur.clear();
            } else if (c != ' ') {
                cur += c;
            }
        }
    }
    return out;
}

/* ── A FRAME ON A RADIO IS COMPRESSED (2026-10-05) ─────────────────────────
 * Palabra's session sends a member's shareable state WHOLE on every new link
 * (sync.hpp, Kind::doc): for the Cat Colony a one-field edit is a 600 KB frame.
 * On a LAN nobody notices; on Bluetooth LE at ~6 KB/s it is a hundred seconds.
 * The state is JSON and deflates about 12:1 (599,720 -> 48,079 bytes), so each
 * frame goes as "Z" + zlib when that is smaller, else "R" + the frame. The
 * compressor is stb_image_write's (compiled once, in app/app.cpp), the
 * inflater stb_image's: nothing new is vendored. Deltas instead of whole
 * states are Palabra's to decide (okf/developer_questions.md). */
std::string pack_frame(const std::string& frame) {
    if (frame.size() > 512) {
        int n = 0;
        unsigned char* z = stbi_zlib_compress((unsigned char*)frame.data(), (int)frame.size(), &n, 6);
        if (z) {
            std::string out;
            if ((std::size_t)n + 1 < frame.size()) out = "Z" + std::string((const char*)z, (std::size_t)n);
            std::free(z);
            if (!out.empty()) return out;
        }
    }
    return "R" + frame;
}

bool unpack_frame(const std::string& bytes, std::string& frame) {
    if (bytes.empty()) return false;
    if (bytes[0] == 'R') {
        frame = bytes.substr(1);
        return true;
    }
    if (bytes[0] != 'Z') return false;
    /* ── INFLATE INTO A BOUNDED BUFFER (2026-12-08) ────────────────────────
     * `stbi_zlib_decode_malloc` grows its buffer until the stream ends, and
     * the 64 MiB ceiling was checked only afterwards: a few kilobytes from any
     * holder of the room key (a removed member, until rotation) inflated to
     * gigabytes first. Now the output buffer starts near the usual ratio and
     * doubles only up to Palabra's own frame ceiling; a stream that does not
     * fit is refused. */
    constexpr std::size_t kCeiling = 64u * 1024 * 1024;
    const int in_len = (int)bytes.size() - 1;
    std::size_t cap = std::min<std::size_t>(kCeiling, std::max<std::size_t>(64 * 1024, (std::size_t)in_len * 8));
    for (;;) {
        frame.resize(cap);
        const int n = stbi_zlib_decode_buffer(&frame[0], (int)cap, bytes.data() + 1, in_len);
        if (n >= 0) {
            frame.resize((std::size_t)n);
            return true;
        }
        if (cap >= kCeiling) break;  // corrupt, or larger than any frame may be
        cap = std::min(kCeiling, cap * 2);
    }
    frame.clear();
    frame.shrink_to_fit();
    return false;
}

std::vector<std::string> split_tabs(const std::string& s) {
    std::vector<std::string> out(1);
    for (char c : s) {
        if (c == '\t') out.emplace_back();
        else out.back() += c;
    }
    return out;
}

/* HORMIGA_SIM_RADIO=listen:<port> | connect:<port>[,<bytes per second>]
 * HORMIGA_SIM_BEACON=listen:<port>;to:<port>,<port>...;rssi:<dBm>  (the open
 * plaza's beacons, as datagrams on 127.0.0.1; `rssi` is how strong this device
 * reads to the others, so a test can stand people near or far) */
std::unique_ptr<maiz::RadioPlatform> sim_radio(const std::string& name) {
    const char* e = std::getenv("HORMIGA_SIM_RADIO");
    const char* b = std::getenv("HORMIGA_SIM_BEACON");
    if ((!e || !*e) && (!b || !*b)) return nullptr;
    maiz::LoopbackRadioOptions o;
    o.name = name.empty() ? "desktop" : name;
    if (e && *e) {
        const std::string s = e;
        const auto colon = s.find(':');
        if (colon == std::string::npos) return nullptr;
        const int port = std::atoi(s.c_str() + colon + 1);
        if (s.compare(0, colon, "listen") == 0) o.listen_port = port;
        else o.connect_port = port;
        if (const auto comma = s.find(','); comma != std::string::npos) o.bytes_per_second = std::atof(s.c_str() + comma + 1);
    }
    if (b && *b) {
        std::string s = b;
        std::size_t at = 0;
        while (at <= s.size()) {
            const auto semi = s.find(';', at);
            const std::string part = s.substr(at, semi == std::string::npos ? std::string::npos : semi - at);
            const auto colon = part.find(':');
            if (colon != std::string::npos) {
                const std::string k = part.substr(0, colon), v = part.substr(colon + 1);
                if (k == "listen") o.beacon_listen_port = std::atoi(v.c_str());
                else if (k == "rssi") o.beacon_rssi = std::atoi(v.c_str());
                else if (k == "to")
                    for (std::size_t p = 0; p <= v.size();) {
                        const auto comma = v.find(',', p);
                        const int port = std::atoi(v.substr(p, comma == std::string::npos ? std::string::npos : comma - p).c_str());
                        if (port > 0) o.beacon_to.push_back(port);
                        if (comma == std::string::npos) break;
                        p = comma + 1;
                    }
            }
            if (semi == std::string::npos) break;
            at = semi + 1;
        }
    }
    return maiz::loopback_radio(o);
}

} // namespace

struct LanRuntime::RadioState {
    maiz::RadioPlatform* radio = nullptr;
    std::unique_ptr<maiz::RadioBridge> bridge;
    bool on[2] = {false, false};
    bool asked[2] = {false, false}; // a prompt is up for it: switch it on when it is granted
    bool resume[2] = {false, false}; // was on when its database closed: on again in the next room
    double asked_check = 0;
    bool node_up = false;
    std::string status;            // the last thing worth telling a person
    std::string self4, tag, room;  // this run's discovery tag; the room it was made for
    std::string announced;         // the announce data last set
    double next_announce = 0;
    std::size_t pipes_seen = 0;
    bool group_seen = false;

    std::map<std::string, RadioNear> near;           // radio peer -> what we know
    std::map<std::string, double> dialled;           // radio peer -> when we last asked to connect
    std::map<std::string, std::string> dest_fp;      // Reticulum destination -> member fingerprint
    std::map<std::string, double> opened;            // destination -> when we last opened a link
    struct Link {
        std::string fp, user, color;
        std::string dest;      // the destination we opened it to ("" when they opened it)
        bool proven = false;   // they proved the room key
        bool carrying = false; // their link_io entry is ours
        bool challenge = false; // opened for a tag: HZC1 first, names only after (see challenge_mac)
        bool vouched = false;  // we checked their HZC1 (we did not open it) and sent our proof
        double since = 0, proof_at = 0;
        std::deque<std::string> out; // frames Node::send refused (its queue was full)
    };
    std::map<std::string, Link> links;               // Reticulum link -> member
    std::map<std::string, double> transfer_started;  // link -> when its Resource began

    // ── the internet (2026-12-07): Reticulum over TCP to entry points ──
    std::unique_ptr<hormiga::rnstcp::Tcp> tcp;
    std::size_t tcp_up_seen = 0;
    std::set<std::string> tag_dests;  // destinations we opened for a room tag (HZC1 first)
    double net_checked = -1e9;
    double pruned = 0;                // opened / tag_dests / dest_fp last trimmed
    std::string net_config;   // what the entry points and the listen port were, to notice a change
};

namespace {

LanRuntime::RadioState& state(LanRuntime& rt) {
    if (!rt.radio) rt.radio = std::make_shared<LanRuntime::RadioState>();
    return *rt.radio;
}

maiz::RadioPlatform* platform(LanRuntime& rt) {
    if (!maiz::radio()) {
        if (auto sim = sim_radio(rt.me.username)) maiz::install_radio(std::move(sim));
    }
    return maiz::radio();
}

/* `transport`: route for others (an entry point, a station). Reticulum takes
 * it at start only, so a node the radios started without it keeps not
 * routing until the process restarts; net_prepare says so. */
bool node_up(LanRuntime& rt, LanRuntime::RadioState& rs, bool transport = false) {
    if (rs.node_up) return true;
    rns::Node& node = rns::Node::instance();
    if (!node.started()) {
        rns::Options o;
        o.storage_dir = (hormiga::profile::dir() / "rns").string();
        o.app_name = "hormiga";
        o.aspects = "members";
        o.transport = transport;
        std::string why;
        if (!node.start(o, &why)) {
            rs.status = "Reticulum would not start: " + why;
            return false;
        }
    }
    (void)rt;
    rs.node_up = true;
    return true;
}

/* The internet's interfaces, from the entry points and the listen port
 * (entry_points()). Looked at every ten seconds, so a line added by
 * `effect rns-entry add` is dialed without a restart; nothing configured,
 * nothing opened. Members only use it once the database is shared (a room). */
void net_prepare(std::vector<maiz::LogEntry>& log, LanRuntime& rt) {
    const double wall = now_seconds();
    if (rt.radio && wall - rt.radio->net_checked < 10.0) return;
    const std::vector<std::string> entries = entry_points();
    const char* listen_env = std::getenv("HORMIGA_RNS_LISTEN");
    const int listen = listen_env ? std::atoi(listen_env) : 0;
    std::string config;
    for (const auto& e : entries) config += e + "\n";
    config += "listen " + std::to_string(listen);
    if (entries.empty() && listen <= 0) {
        if (rt.radio) rt.radio->net_checked = wall;
        if (rt.radio && rt.radio->tcp) { // the last entry point was removed
            rt.radio->tcp->close();
            rt.radio->tcp.reset();
            rt.radio->net_config.clear();
            log.push_back({"info", "share", "reticulum: no entry points left; off the internet"});
        }
        return;
    }
    if (!rt.radio) rt.radio = std::make_shared<LanRuntime::RadioState>();
    LanRuntime::RadioState& rs = *rt.radio;
    rs.net_checked = wall;
    if (rs.tcp && config == rs.net_config) return;
    if (!node_up(rt, rs, listen > 0)) {
        log.push_back({"warn", "share", "reticulum: " + rs.status});
        return;
    }
    if (rs.tcp) rs.tcp->close();
    rs.tcp = std::make_unique<hormiga::rnstcp::Tcp>(rns::Node::instance());
    rs.net_config = config;
    for (const auto& text : entries) {
        hormiga::rnstcp::Endpoint ep;
        std::string why;
        if (!hormiga::rnstcp::parse_endpoint(text, ep, &why)) {
            log.push_back({"warn", "share", "reticulum: entry point " + text + " skipped: " + why});
            continue;
        }
        rs.tcp->add_client(ep);
        log.push_back({"info", "share", "reticulum: dialing the entry point " + ep.text()});
    }
    if (listen > 0) {
        std::string why;
        if (rs.tcp->listen(listen, {}, &why))
            log.push_back({"info", "share", "reticulum: an entry point on port " + std::to_string(listen)});
        else
            log.push_back({"warn", "share", "reticulum: could not listen on " + std::to_string(listen) + ": " + why});
    }
    if (rs.room.empty() && !rt.room_key.empty()) rs.room = room6(rt.room_key);
}

/* What carries the links, for the log and the transfer bar. */
std::string carrier(const LanRuntime::RadioState& rs) {
    const bool radios = rs.radio && (rs.on[0] || rs.on[1]);
    if (radios && !rs.tcp) return rs.bridge && !rs.bridge->group().empty() ? "Wi-Fi Direct" : "Bluetooth";
    if (!radios && rs.tcp) return "the internet";
    return "Reticulum";
}

} // namespace

maiz::RadioPlatform* LanRuntime::radio_platform(HormigaApp& app) { return platform(of(app)); }

bool LanRuntime::radio_available() {
    return maiz::radio() != nullptr || std::getenv("HORMIGA_SIM_RADIO") != nullptr ||
           std::getenv("HORMIGA_SIM_BEACON") != nullptr;
}

int LanRuntime::radio_access(HormigaApp& app, int kind) {
    maiz::RadioPlatform* r = platform(of(app));
    return (int)(r ? r->access((maiz::RadioKind)kind) : maiz::RadioAccess::Unavailable);
}

bool LanRuntime::radio_on(HormigaApp& app, int kind) {
    LanRuntime& rt = of(app);
    return rt.radio && kind >= 0 && kind < 2 && rt.radio->on[kind];
}

bool LanRuntime::radio_switch(HormigaApp& app, int kind, bool on, std::string* why) {
    LanRuntime& rt = of(app);
    RadioState& rs = state(rt);
    maiz::RadioPlatform* r = platform(rt);
    auto fail = [&](const std::string& s) {
        rs.status = s;
        if (why) *why = s;
        return false;
    };
    if (kind < 0 || kind > 1) return fail("no such radio");
    const auto k = (maiz::RadioKind)kind;
    if (!on) {
        if (r && rs.on[kind]) r->stop(k);
        rs.on[kind] = false;
        rs.asked[kind] = false;
        rs.resume[kind] = false; // the person said off: not on again in the next database
        if (!rs.on[0] && !rs.on[1]) {
            if (rs.bridge) rs.bridge->clear();
            if (!rs.tcp) { // the internet's links are not the radios' to end
                rns::Node& node = rns::Node::instance();
                for (const auto& [link, l] : rs.links) node.close(link);
            }
            rs.near.clear();
        }
        rs.status = kind == kRadioBle ? "Bluetooth is off for Hormiga" : "Wi-Fi Direct is off for Hormiga";
        app.log.push_back({"info", "share", rs.status});
        return true;
    }
    if (!r) return fail("this device has no radio Hormiga can use");
    if (rt.room_key.empty()) return fail("this database is not shared yet: there is no room to find members of");
    const auto access = r->access(k);
    if (access == maiz::RadioAccess::Unavailable) return fail(kind == kRadioBle ? "this device has no Bluetooth LE"
                                                                               : "this device has no Wi-Fi Direct");
    if (access != maiz::RadioAccess::Ready) {
        // the system's prompt, or "turn it on"; radio_tick finishes the switch once it is granted
        rs.asked[kind] = access != maiz::RadioAccess::Denied && r->request(k);
        if (!rs.asked[kind] && access != maiz::RadioAccess::Denied) return fail("the system did not ask; try again");
        return fail(access == maiz::RadioAccess::Denied ? "permission was refused: allow Nearby devices in the "
                                                          "system's settings for Hormiga"
                                                        : "asking for permission");
    }
    if (!node_up(rt, rs)) return fail(rs.status);
    if (rs.self4.empty()) {
        unsigned char b[4];
        randombytes_buf(b, sizeof b);
        rs.self4 = hex(b, sizeof b);
    }
    rs.room = room6(rt.room_key);
    rs.tag = rs.room + rs.self4;
    if (!rs.bridge) rs.bridge = std::make_unique<maiz::RadioBridge>(*r);
    rs.radio = r;
    if (!r->start(k, rs.tag)) return fail("the radio would not start");
    rs.on[kind] = true;
    rs.asked[kind] = false;
    rs.status = kind == kRadioBle ? "Looking for members over Bluetooth" : "Looking for members over Wi-Fi Direct";
    app.log.push_back({"info", "share", rs.status});
    return true;
}

std::vector<LanRuntime::RadioNear> LanRuntime::radio_near(HormigaApp& app) {
    LanRuntime& rt = of(app);
    std::vector<RadioNear> out;
    if (!rt.radio) return out;
    for (const auto& [peer, n] : rt.radio->near) out.push_back(n);
    return out;
}

std::string LanRuntime::radio_status(HormigaApp& app) {
    LanRuntime& rt = of(app);
    return rt.radio ? rt.radio->status : std::string();
}

bool LanRuntime::net_active(HormigaApp& app) {
    LanRuntime& rt = of(app);
    return rt.radio && rt.radio->tcp != nullptr;
}

void LanRuntime::radio_tick(HormigaApp& app, double now) {
    LanRuntime& rt = of(app);
    net_prepare(app.log, rt); // the internet's entry points, if this device has any
    if (!rt.radio) return;
    if ((rt.radio->asked[0] || rt.radio->asked[1]) && now_seconds() - rt.radio->asked_check > 1.0) {
        rt.radio->asked_check = now_seconds(); // the prompt answered? (once a second: it is a JNI call)
        for (int k = 0; k < 2; ++k) {
            if (!rt.radio->asked[k] || !maiz::radio()) continue;
            const auto a = maiz::radio()->access((maiz::RadioKind)k);
            if (a == maiz::RadioAccess::Ready) radio_switch(app, k, true, nullptr);
            else if (a == maiz::RadioAccess::Denied) {
                rt.radio->asked[k] = false;
                rt.radio->status = "permission was refused: allow Nearby devices in the system's settings for Hormiga";
            }
        }
    }
    if ((!rt.radio->radio && !rt.radio->tcp) || !rt.radio->node_up) return;
    RadioState& rs = *rt.radio;
    rns::Node& node = rns::Node::instance();
    const bool net = rs.tcp != nullptr;
    if (net && rt.room_key.empty()) { // on the network (and routing, if an entry point), no room to look for
        node.loop();
        rs.tcp->pump();
        return;
    }

    /* ── ANOTHER DATABASE OPENED: EVERY LINK OF THE OLD ONE ENDS (2026-10-18) ──
     * This used to restart the radios and keep the Reticulum links, and the
     * "carry again" branch below then handed the new database's frames to a
     * device that had only ever proven the OLD room: the author's test colony
     * kept pouring into the next database opened. A link proves one room; a new
     * room is new links, proven again. The radios that were on come back on in
     * the new room if it has one, and stay off if it has none. */
    if (net && rs.room.empty() && !rs.on[0] && !rs.on[1]) rs.room = room6(rt.room_key); // first room seen
    if ((rs.on[0] || rs.on[1] || net) && room6(rt.room_key) != rs.room) {
        for (const auto& [link, l] : rs.links) node.close(link);
        {
            std::lock_guard<std::mutex> lk(rt.mu);
            for (const auto& [link, l] : rs.links)
                if (l.carrying) rt.link_io.erase(l.fp);
        }
        rs.links.clear();
        rs.dest_fp.clear();
        rs.opened.clear();
        rs.dialled.clear();
        rs.near.clear();
        rs.transfer_started.clear();
        rs.tag_dests.clear();
        rs.announced.clear();
        node.set_announce_data(std::string());
        if (rs.bridge) rs.bridge->clear();
        for (int k = 0; k < 2; ++k)
            if (rs.on[k] && rs.radio) {
                rs.radio->stop((maiz::RadioKind)k);
                rs.on[k] = false;
                rs.resume[k] = true;
            }
        rs.room.clear();
        if (net) rs.room = room6(rt.room_key); // the entry points stay dialed; the new room is looked for
        rs.status = "The database closed; its members' links ended";
        app.log.push_back({"info", "share", "radio: the database closed, so every link made for it ended"});
    }
    if (!rs.on[0] && !rs.on[1] && !rt.room_key.empty() && (rs.resume[0] || rs.resume[1]))
        for (int k = 0; k < 2; ++k)
            if (rs.resume[k]) {
                rs.resume[k] = false;
                radio_switch(app, k, true, nullptr); // in this database's room
            }
    const bool radios = rs.radio && (rs.on[0] || rs.on[1]);
    if (!radios && !net) return;
    const std::string mine = fingerprint(rt);
    const double wall = now_seconds();
    static const bool trace = std::getenv("HORMIGA_SYNC_TRACE") != nullptr; // a harness reads it

    // ── the radio: who is near, and whom to connect ──────────────────────────
    std::vector<maiz::RadioEvent> rev;
    if (radios) {
        rs.radio->poll(rev);
        hormiga::plazalive::note_radio_polled();  // the plaza takes its beacons from here this frame
    }
    for (const auto& e : rev) {
        if (e.type == maiz::RadioEvent::Type::beacon) {  // the open plaza's, not a member's
            hormiga::plazalive::feed(e);
            continue;
        }
        auto& n = rs.near[e.peer];
        n.peer = e.peer;
        n.kind = (int)e.kind;
        if (!e.name.empty()) n.name = e.name;
        if (e.rssi) n.rssi = e.rssi;
        n.seen = wall;
        using T = maiz::RadioEvent::Type;
        switch (e.type) {
        case T::found:
            n.member = e.tag.size() >= 12 && e.tag.compare(0, 12, rs.room) == 0;
            if (n.member && !n.linked && e.tag.size() >= 20 && rs.self4 < e.tag.substr(12, 8) &&
                (!rs.dialled.count(e.peer) || wall - rs.dialled[e.peer] > 10.0)) {
                rs.dialled[e.peer] = wall;
                rs.radio->connect(e.kind, e.peer);
            }
            break;
        case T::connected: n.linked = true; break;
        case T::disconnected: n.linked = false; break;
        case T::lost: rs.near.erase(e.peer); break;
        case T::group: rs.status = "A Wi-Fi Direct group formed (" + e.detail + ")"; break;
        case T::group_gone: rs.status = "The Wi-Fi Direct group ended"; break;
        case T::error: rs.status = e.detail; app.log.push_back({"warn", "share", "radio: " + e.detail}); break;
        default: break;
        }
    }
    for (auto it = rs.near.begin(); it != rs.near.end();) // a peer not heard for a minute is gone
        it = !it->second.linked && wall - it->second.seen > 60.0 ? rs.near.erase(it) : std::next(it);
    if (rs.bridge && radios) rs.bridge->handle(rev);

    // ── Reticulum ───────────────────────────────────────────────────────────
    node.loop();
    if (rs.bridge) rs.bridge->pump();
    std::size_t tcp_up = 0;
    if (rs.tcp) {
        rs.tcp->pump();
        for (const auto& s : rs.tcp->stats()) tcp_up += s.up ? 1 : 0;
    }
    {
        // public: a rotating room tag only; radios alone: the older form, which older phones read
        const nlohmann::json a = net ? nlohmann::json{{"t", room_tag(rt.room_key, hour_now())}}
                                     : nlohmann::json{{"room", rs.room}, {"fp", mine}, {"user", rt.me.username}};
        const std::string data = a.dump();
        if (data != rs.announced) {
            node.set_announce_data(data);
            rs.announced = data;
        }
    }
    const std::size_t pipes = rs.bridge ? rs.bridge->pipes().size() : 0;
    const bool group = rs.bridge && !rs.bridge->group().empty();
    const bool fresh = pipes > rs.pipes_seen || (group && !rs.group_seen) || tcp_up > rs.tcp_up_seen;
    rs.pipes_seen = pipes;
    rs.group_seen = group;
    rs.tcp_up_seen = tcp_up;
    if ((pipes || group || tcp_up) && (fresh || wall >= rs.next_announce)) {
        node.announce();
        // every node of a public network hears each announce: once a minute there, and at once when a link appears
        rs.next_announce = wall + (net ? 60.0 : 5.0);
    }

    std::set<std::string> members, left;
    {
        std::lock_guard<std::mutex> lk(rt.mu);
        members = rt.member_fps;
        left = rt.left_fps;
    }
    // a station admits whoever proves the room and has not left (Q158); a member, its registry
    const bool by_room = rt.admit_by_room;
    auto admitted = [&](const std::string& fp) { return by_room ? !left.count(fp) : members.count(fp) > 0; };
    auto send_proof = [&](const std::string& link) {
        const std::string msg = "HZP1\t" + mine + "\t" + rt.me.username + "\t" + rt.me.color + "\t" +
                                proof_mac(rt.room_key, link, mine);
        node.send(link, msg);
    };
    auto send_challenge = [&](const std::string& link) {
        node.send(link, "HZC1\t" + challenge_mac(rt.room_key, link));
    };
    std::vector<rns::Event> ev;
    node.poll(ev);
    for (const auto& e : ev) {
        using T = rns::Event::Type;
        if (e.type == T::announce) {
            const auto j = nlohmann::json::parse(e.bytes, nullptr, false);
            if (!j.is_object()) continue;
            if (j.contains("t")) { // a public announce: a room tag, nobody named
                if (!j["t"].is_string() || !tag_ok(j["t"].get<std::string>(), rt.room_key)) continue;
                if (!(node.destination() < e.destination)) continue; // the lower destination opens
                /* A tag is public, so a stranger can copy it and announce it from
                 * many destinations (the swarm's review, 2026-12-07): open at most
                 * 8 links that have not proven the room yet. */
                std::size_t opening = 0;
                bool have = false;
                for (const auto& [link, l] : rs.links) {
                    have = have || l.dest == e.destination;
                    opening += !l.proven && !l.dest.empty();
                }
                if (opening >= 8) continue;
                if (have || (rs.opened.count(e.destination) && wall - rs.opened[e.destination] < 15.0)) continue;
                rs.opened[e.destination] = wall;
                rs.tag_dests.insert(e.destination);
                node.open(e.destination);
                continue;
            }
            /* The older announce names its device, and its flow sends our proof
             * first. Anyone on the internet could replay one heard over a radio
             * (the swarm's review, 2026-12-07), so with the internet on it is
             * not trusted: older devices meet this one over radio only, with the
             * internet off, until they update. */
            if (rs.tcp) continue;
            if (j.value("room", "") != rs.room) continue;
            const std::string fp = j.value("fp", "");
            if (fp.empty() || fp == mine || !admitted(fp)) continue;
            rs.dest_fp[e.destination] = fp;
            bool have = false;
            for (const auto& [link, l] : rs.links) have = have || l.fp == fp;
            if (have || !(mine < fp) || (rs.opened.count(e.destination) && wall - rs.opened[e.destination] < 15.0))
                continue;
            rs.opened[e.destination] = wall;
            node.open(e.destination);
        } else if (e.type == T::link_established) {
            auto& l = rs.links[e.link];
            l.dest = e.destination;
            if (auto d = rs.dest_fp.find(e.destination); d != rs.dest_fp.end()) l.fp = d->second;
            l.since = l.proof_at = wall;
            l.challenge = !e.destination.empty() && rs.tag_dests.count(e.destination);
            // they opened it: we show ourselves only after they prove the room (their HZC1 or HZP1)
            if (l.challenge) send_challenge(e.link);
            else if (!e.destination.empty()) send_proof(e.link);
        } else if (e.type == T::data) {
            auto it = rs.links.find(e.link);
            if (it == rs.links.end()) continue;
            auto& l = it->second;
            /* A PROOF IS ONE PACKET, and packets are fire-and-forget: each side
             * resends its own until it has the other's, and a proof arriving on a
             * link already proven means ours was lost -- send it again. */
            if (l.proven && e.bytes.rfind("HZP1\t", 0) == 0) {
                send_proof(e.link);
                continue;
            }
            if (l.proven && e.bytes.rfind("HZC1\t", 0) == 0) continue; // a resent challenge, already answered
            if (!l.proven && e.bytes.rfind("HZC1\t", 0) == 0) {
                // they opened this link for our tag: the room first, then our name
                const std::string mac = e.bytes.substr(5), want = challenge_mac(rt.room_key, e.link);
                if (!l.dest.empty() || mac.size() != want.size() ||
                    sodium_memcmp(mac.data(), want.data(), want.size()) != 0) {
                    app.log.push_back({"warn", "share", "reticulum: a device without the room key tried to sync; closed"});
                    node.close(e.link);
                    continue;
                }
                l.vouched = true;
                send_proof(e.link);
                continue;
            }
            if (!l.proven) {
                const auto f = split_tabs(e.bytes);
                const bool ok = f.size() == 5 && f[0] == "HZP1" && f[1] != mine && admitted(f[1]) &&
                                (l.fp.empty() || l.fp == f[1]) && f[4].size() == crypto_auth_BYTES * 2 &&
                                sodium_memcmp(f[4].data(), proof_mac(rt.room_key, e.link, f[1]).data(),
                                              f[4].size()) == 0;
                if (!ok) {
                    app.log.push_back({"warn", "share", "radio: a device that is not a member tried to sync; closed"});
                    node.close(e.link);
                    continue;
                }
                l.fp = f[1];
                l.user = f[2];
                l.color = f[3];
                l.proven = true;
                // our proof, if it has not gone yet: they opened it the old way, or we opened it for a tag
                if ((l.dest.empty() && !l.vouched) || l.challenge) send_proof(e.link);
                app.log.push_back({"info", "share", "radio: " + l.user + " is near, over " + carrier(rs)});
                continue;
            }
            if (!l.carrying) continue;
            std::string frame;
            if (!unpack_frame(e.bytes, frame)) {
                app.log.push_back({"warn", "share", "radio: a frame from " + l.user + " did not unpack; dropped"});
                continue;
            }
            if (trace)
                std::fprintf(stderr, "[radio] in %zu bytes (%zu on the air) from %s\n", frame.size(), e.bytes.size(),
                             l.user.c_str());
            std::lock_guard<std::mutex> lk(rt.mu);
            if (auto io = rt.link_io.find(l.fp); io != rt.link_io.end()) io->second.in.push_back(std::move(frame));
        } else if (e.type == T::link_closed) {
            auto it = rs.links.find(e.link);
            if (it == rs.links.end()) continue;
            if (it->second.carrying) {
                std::lock_guard<std::mutex> lk(rt.mu);
                rt.link_io.erase(it->second.fp);
            }
            if (it->second.proven) app.log.push_back({"info", "share", "radio: " + it->second.user + " went out of reach"});
            rs.links.erase(it);
        }
    }

    // ── frames: Network's, both ways, on the links we carry ──────────────────
    const std::int64_t epoch = (std::int64_t)std::time(nullptr);
    std::vector<std::string> unproven;
    for (auto& [link, l] : rs.links) {
        if (!l.proven) {
            if (wall - l.since > 30.0) unproven.push_back(link);
            else if (wall - l.proof_at > 4.0) {
                l.proof_at = wall;
                if (l.challenge) send_challenge(link);                  // we opened it for a tag
                else if (!l.dest.empty() || l.vouched) send_proof(link); // we opened it the old way, or vouched
                // they opened it and have proven nothing: we say nothing
            }
            continue;
        }
        if (!admitted(l.fp)) { // proven once, and no longer admitted in this database
            unproven.push_back(link);
            continue;
        }
        std::lock_guard<std::mutex> lk(rt.mu);
        auto io = rt.link_io.find(l.fp);
        if (!l.carrying && io == rt.link_io.end()) { // the LAN is not carrying them: we are
            rt.link_io[l.fp].carrying = true;
            l.carrying = true;
            rt.thread_log.push_back({"info", "sync: reached " + l.user + " over " + carrier(rs) + ", carrying frames"});
            io = rt.link_io.find(l.fp);
        } else if (l.carrying && io == rt.link_io.end()) {
            rt.link_io[l.fp].carrying = true; // the network reopened in this same room: carry again
            io = rt.link_io.find(l.fp);
        }
        if (!l.carrying) continue;
        for (auto& f : io->second.out) l.out.push_back(pack_frame(f));
        io->second.out.clear();
        while (!l.out.empty()) {
            std::string why;
            if (!node.send(link, l.out.front(), &why)) {
                if (trace) std::fprintf(stderr, "[radio] held %zu bytes: %s\n", l.out.front().size(), why.c_str());
                break;
            }
            if (trace) std::fprintf(stderr, "[radio] out %zu bytes to %s\n", l.out.front().size(), l.user.c_str());
            l.out.pop_front();
        }
        // here, for the roster and the Migos screen, unless the LAN already says so
        auto& a = rt.present[l.fp];
        if (a.address.empty()) {
            a.fingerprint = l.fp;
            a.user = l.user;
            a.color = l.color;
            a.seen = epoch;
        }
    }

    /* AT MOST 16 LINKS WAIT FOR A PROOF (2026-12-07). On a public network anyone
     * may open links to an announced destination and then say nothing; each costs
     * memory for 30 s. Past the cap the newest of those they opened are closed. */
    {
        constexpr std::size_t kMaxUnproven = 16;
        std::vector<std::pair<double, std::string>> waiting;
        for (const auto& [link, l] : rs.links) // either way: ones we opened on a copied tag count too
            if (!l.proven && std::find(unproven.begin(), unproven.end(), link) == unproven.end())
                waiting.push_back({l.since, link});
        if (waiting.size() > kMaxUnproven) {
            std::sort(waiting.begin(), waiting.end());
            for (std::size_t i = kMaxUnproven; i < waiting.size(); ++i) unproven.push_back(waiting[i].second);
        }
    }
    for (const auto& link : unproven) node.close(link); // its link_closed tidies up

    /* What was opened, and for whom, is kept for the length of a tag's life
     * (three hours) and no longer, and never more than 4096 entries: a stream
     * of announces from new destinations must not grow memory without end. */
    if (wall - rs.pruned > 60.0) {
        rs.pruned = wall;
        std::set<std::string> live;
        for (const auto& [link, l] : rs.links) live.insert(l.dest);
        for (auto it = rs.opened.begin(); it != rs.opened.end();)
            it = (wall - it->second > 3 * 3600.0 && !live.count(it->first)) ? rs.opened.erase(it) : std::next(it);
        if (rs.opened.size() > 4096) {
            std::vector<std::pair<double, std::string>> by_age;
            for (const auto& [d, at] : rs.opened) by_age.push_back({at, d});
            std::sort(by_age.begin(), by_age.end());
            for (std::size_t i = 0; i + 4096 < by_age.size(); ++i)
                if (!live.count(by_age[i].second)) rs.opened.erase(by_age[i].second);
        }
        for (auto it = rs.tag_dests.begin(); it != rs.tag_dests.end();)
            it = (rs.opened.count(*it) || live.count(*it)) ? std::next(it) : rs.tag_dests.erase(it);
        for (auto it = rs.dest_fp.begin(); it != rs.dest_fp.end();)
            it = (rs.opened.count(it->first) || live.count(it->first)) ? std::next(it) : rs.dest_fp.erase(it);
    }

    // ── progress: Reticulum's Resources are the transfers worth a bar ───────
    std::set<std::string> moving;
    for (const auto& t : node.transfers()) {
        auto l = rs.links.find(t.link);
        if (l == rs.links.end() || !l->second.carrying) continue;
        moving.insert(t.link);
        if (!rs.transfer_started.count(t.link)) rs.transfer_started[t.link] = wall;
        std::lock_guard<std::mutex> lk(rt.mu);
        auto& x = rt.transfers[l->second.fp];
        x.what = "changes, over " + carrier(rs);
        x.done = (long long)t.done;
        x.total = (long long)t.total;
        x.sending = !t.incoming;
        x.started = rs.transfer_started[t.link];
        x.finished = -1.0;
    }
    for (auto it = rs.transfer_started.begin(); it != rs.transfer_started.end();) {
        if (moving.count(it->first)) { ++it; continue; }
        if (auto l = rs.links.find(it->first); l != rs.links.end()) {
            std::lock_guard<std::mutex> lk(rt.mu);
            if (auto x = rt.transfers.find(l->second.fp); x != rt.transfers.end() && x->second.finished < 0) {
                x->second.done = x->second.total;
                x->second.finished = wall;
            }
        }
        it = rs.transfer_started.erase(it);
    }
    // the radio's strength, where the LAN's beacon count does not say it
    int rssi = 0; // the best linked member's; LE reports one per peer, not per Reticulum link
    for (const auto& [peer, n] : rs.near)
        if (n.linked && n.member && n.rssi && (!rssi || n.rssi > rssi)) rssi = n.rssi;
    for (const auto& [link, l] : rs.links)
        if (l.carrying && rssi && !rt.heard_mark.count(l.fp))
            rt.strength[l.fp] = std::clamp((float)(rssi + 100) / 50.0f, 0.0f, 1.0f); // -100..-50 dBm
    (void)now;
}

#else // no Reticulum in this build: the radios are absent, and say so

struct LanRuntime::RadioState {};
bool LanRuntime::radio_available() { return false; }
maiz::RadioPlatform* LanRuntime::radio_platform(HormigaApp&) { return nullptr; }
int LanRuntime::radio_access(HormigaApp&, int) { return (int)maiz::RadioAccess::Unavailable; }
bool LanRuntime::radio_on(HormigaApp&, int) { return false; }
bool LanRuntime::radio_switch(HormigaApp&, int, bool, std::string* why) {
    if (why) *why = "this build of Hormiga has no Reticulum";
    return false;
}
void LanRuntime::radio_tick(HormigaApp&, double) {}
std::vector<LanRuntime::RadioNear> LanRuntime::radio_near(HormigaApp&) { return {}; }
std::string LanRuntime::radio_status(HormigaApp&) { return {}; }
bool LanRuntime::net_active(HormigaApp&) { return false; }

#endif
