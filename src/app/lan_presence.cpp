/* app/lan_presence.cpp — who else is here (lan-sharing.md §6): the beacon's
 * payload each second, sealed presence in and out, and the colour rule. */
#include "app/plaza_live.hpp"
#include "app/lan_internal.hpp"

#include "app/reliability_log.hpp"  // the heartbeat: when this device is on
#include "voidmaiz/lan.hpp"  // this device's networks, for the Migos screen's diagnosis

#include <algorithm>
#include <cctype>
#include <sstream>

namespace fs = std::filesystem;
using namespace lan_detail;

/* ── presence ───────────────────────────────────────────────────────────────── */

/* BY ID WHEN THE PEER SENT IDS (2026-09-19). The author made a PRIVATE note on
 * one device and a shared note on another, both named `note-1`, and the private
 * one lit up with the other person's colour: a name is a handle two members can
 * both mint, and matching on it cannot tell their runes apart. */
std::vector<const hormiga::lan::Activity*> LanRuntime::on_rune(const LanRuntime& rt, const std::string& rune,
                                                                const std::string& id) {
    std::vector<const hormiga::lan::Activity*> out;
    for (const auto& [fp, a] : rt.present) {
        const auto& keys = a.ids.empty() || id.empty() ? a.selection : a.ids;
        const std::string& want = a.ids.empty() || id.empty() ? rune : id;
        if (std::find(keys.begin(), keys.end(), want) != keys.end()) out.push_back(&a);
    }
    return out;
}

/* ── typed addresses ────────────────────────────────────────────────────────── */

static fs::path typed_addresses_file() { return hormiga::profile::dir() / "lan-addresses.txt"; }

void LanRuntime::load_typed_addresses(LanRuntime& rt) {
    if (rt.typed_loaded) return;
    rt.typed_loaded = true;
    std::istringstream in(slurp(typed_addresses_file()));
    for (std::string line; std::getline(in, line);) {
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
        if (maiz::lan::Ipv4::parse(line) && rt.typed_addresses.size() < 8) rt.typed_addresses.push_back(line);
    }
}

void LanRuntime::save_typed_addresses(const LanRuntime& rt) {
    std::string out;
    for (const auto& a : rt.typed_addresses) out += a + "\n";
    write_atomic(typed_addresses_file(), out);
}

std::string LanRuntime::color_of(const LanRuntime& rt, const std::string& fp) {
    auto it = rt.shown_color.find(fp);
    return it != rt.shown_color.end() ? it->second : std::string("#888888");
}

void LanRuntime::tick(HormigaApp& app, double now) {
    // nothing to do until something has used the runtime, except noticing a
    // database that has a room key (presence) -- checked once a second
    static double last_probe = -100.0;
    /* Every long-running loop comes through here (the window, lan-stay,
     * server run), so this is where the device measures itself: once a
     * minute, whether anything is shared or not (reliability.md §2). */
    hormiga::reliability::heartbeat();
    if (!app.lan) {
        if (now - last_probe < 2.0) return;
        last_probe = now;
        const auto& share = app.share_settings_now();
        if (!share.presence || share.node.empty()) return;
        if (slurp(database_file(app, share.key_file)).size() != 32) return;
    }
    LanRuntime& rt = of(app);

    // thread results into the log strip
    {
        std::lock_guard<std::mutex> lk(rt.mu);
        static const bool trace = std::getenv("HORMIGA_SYNC_TRACE") != nullptr; // a harness reads it
        for (const auto& [lvl, msg] : rt.thread_log) {
            app.log.push_back({lvl, "share", msg});
            if (trace) std::fprintf(stderr, "[%s] share: %s\n", lvl.c_str(), msg.c_str());
        }
        rt.thread_log.clear();
        if (!rt.joined_miga.empty() && !rt.joining && !rt.finishing) {
            rt.finishing = true;
            app.run_busy("Opening the shared database", [&app] { LanRuntime::finish_join(app); });
        }
    }
    radio_tick(app, now); // every frame: Reticulum over the radios needs pumping (lan_radio.cpp)
    hormiga::plazalive::tick(app);  // the open plaza: my beacon, and who is around me
    if (now - rt.checked_at < 1.0) return;
    rt.checked_at = now;

    const maiz::Scene farm = project(app.core, kAntfarmMantle);
    const auto share = hormiga::collab::share_settings(farm);
    const std::vector<fs::path> dirs = app.key_dirs();
    const std::string id = database_id(app, false);
    const std::string which = u8(dirs.front()) + "|" + app.state_name + "|" + share.key_file + "|" + id;
    if (rt.room_for != which) {
        rt.room_for = which;
        // this database's room, from this database's keyring (lan_share.hpp, database_file)
        rt.room_key = hormiga::lan::database_room(slurp(database_file(app, share.key_file)), id);
        {
            std::lock_guard<std::mutex> lk(rt.mu);
            rt.link_room = rt.room_key;
        }
        const auto ms = hormiga::collab::membership_settings(farm);
        rt.members_file = database_file(app, ms.file);
        rt.stations_file = id.empty() ? fs::path() : database_file(app, "stations.txt");
        rt.members_read_at = -100.0;
        rt.present.clear();
    }
    const bool presence = share.presence && !rt.room_key.empty() && !rt.me.username.empty();
    const bool want = rt.sharing || rt.discovering || presence;
    auto lan_listening = [&](bool on) {
        if (rt.lan_listening == on) return;
        rt.lan_listening = on;
        if (!app.on_lan_listening) return;  // a phone's multicast lock
        if (const std::string why = app.on_lan_listening(on); !why.empty())
            app.log.push_back({"warn", "share", "no Wi-Fi multicast lock (" + why +
                                                    "): this phone may not hear other devices"});
    };
    if (!want) {
        if (rt.beacon) rt.beacon->stop();
        rt.beacon.reset();
        lan_listening(false);
        rt.present.clear();
        rt.alone_since = -1.0;
        rt.alone_seconds = 0.0;
        rt.listening = false;  // the member-sync listener stops with presence
        return;
    }

    const std::string fp = fingerprint(rt);
    hormiga::sync::PeerInfo self;
    self.peer_id = (rt.sharing || presence) ? "hz" + fp : std::string();  // discovering alone stays quiet
    self.display = rt.me.username;
    self.fingerprint = fp;
    self.port = (std::uint16_t)share.port;
    std::string sealed, room;
    if (presence) {
        hormiga::lan::Activity me;
        me.fingerprint = fp;
        me.user = rt.me.username;
        me.color = rt.me.color;
        static const char* kSections[] = {"Data", "Builder", "Antfarm", "Map"};
        me.section = app.section >= 0 && app.section < 4 ? kSections[app.section] : "";
        me.mantle = app.scene.mantle;
        me.sync_port = lan_detail::member_sync_port(share.port);   // where this device listens for member sync
        me.selection = app.ed.selection;
        for (const auto& s : me.selection) {
            const auto* n = app.scene.find(s);
            me.ids.push_back(n ? n->id : std::string());
        }
        /* WHAT WE ACTUALLY SEND, from 0.1.5: Void Maiz composes it from this
         * frame's surfaces, applies the sender's switches, and drops every
         * selected rune the share filter keeps on this device. The legacy
         * fields above go out beside it for a 0.1.4 peer. */
        maiz::Profile self_profile;
        self_profile.id = fp;
        self_profile.name = rt.me.username;
        self_profile.rgb = hormiga::collab::rgb_of(rt.me.color);
        me.presence = maiz::presence_to_json(
            maiz::compose_presence(self_profile, maiz::selection_ids(app.scene, app.ed.selection),
                                   app.surfaces, app.net_settings.send, app.scene, app.share_now));
        me.version = rt.shown_version;  // members compare this before connecting (§3b)
        sealed = hormiga::lan::seal_activity(me, rt.room_key);
        room = hormiga::lan::room_id(rt.room_key);
    }
    Offer offer;
    if (rt.sharing) {
        offer.db = config(app.core, "org.name");
        if (offer.db.empty() && !rt.plan.items.empty()) offer.db = fs::path(rt.plan.items.front().rel).stem().string();
        offer.description = config(app.core, "org.description");
        offer.user = rt.me.username;
        offer.color = rt.me.color;
        offer.port = share.port;
    }
    self.extra = hormiga::lan::beacon_extra(rt.sharing ? &offer : nullptr, room, sealed);
    /* HORMIGA_NO_BEACON: no LAN presence at all, so two processes on one
     * computer can only meet over the radio (lan_radio.cpp's two-process run). */
    static const bool no_beacon = std::getenv("HORMIGA_NO_BEACON") != nullptr;
    if (no_beacon) {
    } else if (!rt.beacon) {
        rt.beacon = std::make_unique<hormiga::sync::Beacon>();
        std::string err;
        if (!rt.beacon->start(self, &err)) {
            app.log.push_back({"warn", "share", "the network beacon would not start: " + err});
            rt.beacon.reset();
            return;
        }
        lan_listening(true);
    } else {
        rt.beacon->announce(self);
    }

    // presence in: members of this room only
    if (presence && rt.beacon) {
        for (const auto& peer : rt.beacon->peers(12)) {
            hormiga::lan::ExtraParts parts;
            if (!hormiga::lan::read_extra(peer.extra, parts) || parts.room != room) continue;
            hormiga::lan::Activity a;
            if (!hormiga::lan::open_activity(parts.sealed, rt.room_key, a) || a.fingerprint == fp) continue;
            a.seen = peer.last_seen;
            a.address = peer.address;
            a.heard = peer.heard;
            rt.present[a.fingerprint] = a;
            /* CONNECTION STRENGTH (2026-09-25): a member announces every 3 s, so
             * over the last ~30 s ten beacons should have arrived. How many did
             * is how much of this link works; a phone at the edge of the Wi-Fi
             * loses datagrams long before it loses the member. */
            auto mark = rt.heard_mark.find(a.fingerprint);
            if (mark == rt.heard_mark.end()) {
                rt.heard_mark[a.fingerprint] = {now, a.heard};
            } else if (now - mark->second.first >= 30.0) {
                const float expected = (float)((now - mark->second.first) / 3.0);
                rt.strength[a.fingerprint] =
                    std::clamp((float)(a.heard - mark->second.second) / std::max(1.0f, expected), 0.0f, 1.0f);
                mark->second = {now, a.heard};
            }
        }
    }
    const std::int64_t cut = (std::int64_t)std::time(nullptr) - 12;
    for (auto it = rt.present.begin(); it != rt.present.end();)
        it = it->second.seen < cut ? rt.present.erase(it) : std::next(it);

    /* ANSWER WHO WE HEARD, BY UNICAST (2026-10-14). Only members: an entry in
     * `present` opened with the room key. If this device hears another's beacon
     * and that one cannot hear ours (a phone, or a Wi-Fi that drops multicast
     * one way), ours now reaches it directly, and both are present. */
    if (rt.beacon) {
        load_typed_addresses(rt);
        std::vector<std::string> direct = rt.typed_addresses;
        for (const auto& [k, a] : rt.present)
            if (!a.address.empty()) direct.push_back(a.address);
        rt.beacon->tell_directly(direct);
    }

    // nobody here although others are members: the network may be keeping us apart
    bool others = false;
    for (const auto& row : rt.member_rows)
        if (auto f = row.find("fingerprint"), l = row.find("left");
            f != row.end() && f->second != fp && (l == row.end() || l->second.empty()))
            others = true;
    if (presence && others && rt.present.empty()) {
        if (rt.alone_since < 0) rt.alone_since = now;
        rt.alone_seconds = now - rt.alone_since;
    } else {
        rt.alone_since = -1.0;
        rt.alone_seconds = 0.0;
    }
    if (now - rt.networks_read_at > 5.0) {
        rt.networks_read_at = now;
        rt.my_networks.clear();
        for (const auto& i : maiz::lan::lan_interfaces()) {
            if (i.virtual_guess) continue;  // WSL, a VPN: not where a phone is
            std::string line = i.name + "  " + i.address.text();
            if (const std::string hint = maiz::lan::network_hint(i.address); !hint.empty()) line += "  (" + hint + ")";
            rt.my_networks.push_back(line);
        }
    }

    /* ── THE ROSTER IS WHAT THE VIEWS READ (Void Maiz, stage A) ──────────────
     * A peer that sends Maiz presence is taken at its word about surfaces and
     * selection; a 0.1.4 peer is rebuilt from the fields it does send. WHO it
     * is comes from the transport either way -- the fingerprint we opened the
     * sealed payload with -- never from the payload, or a peer could speak as
     * another. The colour is the members registry's, so no two people are
     * shown alike whatever they each prefer. */
    app.roster.set_self(fp);
    for (const auto& [peer_fp, a] : rt.present) {
        maiz::PresenceState ps;
        if (a.presence.empty() || !maiz::presence_from_json(a.presence, ps)) {
            ps = {};
            ps.selection = a.ids.empty() ? a.selection : a.ids;
            if (!a.section.empty()) { ps.surfaces = {a.section}; ps.focus = a.section; }
        }
        ps.who.id = peer_fp;
        ps.who.name = a.user;
        ps.who.rgb = hormiga::collab::rgb_of(color_of(rt, peer_fp));
        app.roster.update(ps, now);
    }
    app.roster.prune(now, 12.0);

    // colours, against the registry
    if (now - rt.members_read_at > 5.0) {
        rt.members_read_at = now;
        rt.member_rows = rt.members_file.empty() ? decltype(rt.member_rows){} : members(app, rt.members_file);
        rt.stations = rt.stations_file.empty() ? decltype(rt.stations){} : read_stations(rt.stations_file);
        std::error_code ec;
        const fs::path cache = hormiga::profile::dir() / "members-cache";
        for (const auto& row : rt.member_rows) {
            auto a = row.find("avatar"), f = row.find("fingerprint");
            if (a == row.end() || f == row.end() || a->second.empty() || f->second.empty()) continue;
            /* A FINGERPRINT IS 16 HEX DIGITS, OR IT IS NOT A FILE NAME (2026-12-08).
             * The registry arrives with a join, from whoever shared the database,
             * and its fingerprint was used as a file name as it stood: "../.." in
             * it wrote a picture of the sharer's choosing outside this folder
             * (server-readiness swarm). Avatars are capped at 512 KiB as well. */
            if (f->second.size() != 16 ||
                !std::all_of(f->second.begin(), f->second.end(), [](char c) { return std::isxdigit((unsigned char)c); }) ||
                a->second.size() > 700 * 1024)
                continue;
            const fs::path png = cache / (f->second + ".png");
            if (!fs::exists(png, ec)) {
                fs::create_directories(cache, ec);
                write_atomic(png, hormiga::lan::unb64(a->second));
            }
            rt.member_avatar[f->second] = u8(png);
        }
    }
    std::vector<hormiga::collab::Present> people;
    auto joined_of = [&](const std::string& key) {
        for (const auto& row : rt.member_rows) {
            auto f = row.find("fingerprint"), j = row.find("joined");
            if (f != row.end() && f->second == key && j != row.end()) return j->second;
        }
        return std::string();
    };
    people.push_back({fp, rt.me.color, joined_of(fp)});
    for (const auto& [k, a] : rt.present) people.push_back({k, a.color, joined_of(k)});
    rt.shown_color = hormiga::collab::assign_colors(people);
    sync_tick(app, now, presence);
}


/* ── station lines (2026-12-05, okf/concepts/platform/station.md) ──────────── */

/* `host[:port] key-or-fingerprint [label...]`. The host is a name, an IPv4
 * address, or an IPv6 address in brackets when a port follows. The second
 * word is the station's whole public key (64 hex, preferred: `server run`
 * prints it) or its 16-hex fingerprint. */
bool LanRuntime::parse_station(const std::string& line, StationLine& out, std::string& error) {
    out = {};
    std::istringstream in(line);
    std::string where, who;
    if (!(in >> where >> who)) return error = "a station line is: host[:port] key [label]", false;
    std::string host = where, port;
    if (where.front() == '[') {
        const auto close = where.find(']');
        if (close == std::string::npos) return error = "an IPv6 address opened with [ needs ]", false;
        host = where.substr(1, close - 1);
        if (close + 1 < where.size()) {
            if (where[close + 1] != ':') return error = "after ] comes :port", false;
            port = where.substr(close + 2);
        }
    } else if (std::count(where.begin(), where.end(), ':') == 1) {
        host = where.substr(0, where.find(':'));
        port = where.substr(where.find(':') + 1);
    }
    if (host.empty()) return error = "no host in " + where, false;
    for (char c : host)
        if (!(std::isalnum((unsigned char)c) || c == '.' || c == '-' || c == ':'))
            return error = "\"" + host + "\" is not a host name or address", false;
    if (!port.empty()) {
        const int p = std::atoi(port.c_str());
        if (p <= 0 || p > 65535 || port.find_first_not_of("0123456789") != std::string::npos)
            return error = "\"" + port + "\" is not a port", false;
        out.port = p;
    }
    std::transform(who.begin(), who.end(), who.begin(), [](unsigned char c) { return (char)std::tolower(c); });
    if (who.find_first_not_of("0123456789abcdef") != std::string::npos || (who.size() != 64 && who.size() != 16))
        return error = "the second word is the station's key (64 hex) or fingerprint (16 hex)", false;
    if (who.size() == 64) {
        for (std::size_t i = 0; i < 64; i += 2) out.public_key.push_back((char)std::stoi(who.substr(i, 2), nullptr, 16));
        out.fingerprint = hormiga::sync::fingerprint_of(out.public_key);
    } else {
        out.fingerprint = who;
    }
    out.host = host;
    /* `pq=<32 hex>`: the station's post-quantum key, pinned (2026-12-08). An
     * older Hormiga reads the word as the start of the label, and dials as
     * before without the pin. */
    if (std::string word; in >> std::ws, in.peek() == 'p' && (in >> word) && word.rfind("pq=", 0) == 0) {
        out.kem = word.substr(3);
        std::transform(out.kem.begin(), out.kem.end(), out.kem.begin(), [](unsigned char c) { return (char)std::tolower(c); });
        if (out.kem.size() != 32 || out.kem.find_first_not_of("0123456789abcdef") != std::string::npos)
            return error = "pq= is followed by the station's post-quantum key fingerprint (32 hex)", false;
    } else if (!word.empty()) {
        out.label = word;  // a label that starts with p
    }
    std::string rest;
    std::getline(in, rest);
    const auto b = rest.find_first_not_of(" \t");
    const std::string tail = b == std::string::npos ? std::string() : rest.substr(b);
    out.label = out.label.empty() ? tail : (tail.empty() ? out.label : out.label + " " + tail);
    return true;
}

std::vector<LanRuntime::StationLine> LanRuntime::read_stations(const fs::path& file) {
    std::vector<StationLine> out;
    std::istringstream in(slurp(file));
    for (std::string line; std::getline(in, line);) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        const auto b = line.find_first_not_of(" \t");
        if (b == std::string::npos || line[b] == '#') continue;
        StationLine s;
        std::string why;
        if (parse_station(line.substr(b), s, why)) out.push_back(std::move(s));
    }
    return out;
}
