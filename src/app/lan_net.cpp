/* app/lan_net.cpp — stage C: the sync seam is Void Maiz's `maiz::Network`.
 *
 * Void Maiz's 2026-09-19 message, §3. What this file is NOT is a sync
 * implementation: the replica loop, the splice, the export set, the conflicts
 * and the file transfer are `voidmaiz_net` over Void Palabra's session. What
 * this file is: the four things an application still owns.
 *
 *   1. WHERE THE REPLICA IS SAVED, and saving it before anything leaves
 *      (`persist` is not optional -- a delta sent before the save re-mints tags
 *      after a crash).
 *   2. WHAT MAY LEAVE: the Antfarm's private tags, and the Antfarm itself
 *      (lan-sharing.md §3a), as the one `ShareFilter` presence reads too.
 *   3. WHICH FIELDS NAME FILES, and where those files live on this device.
 *   4. MOVING BYTES. `Network` opens no socket; our room-key-sealed LAN session
 *      carries its frames. The author decided on 2026-09-19 that it may, **on
 *      the LAN only**, before Palabra's trust model lands.
 *
 * THE THREADS ONLY MOVE BYTES. `Network` is not thread-safe and the replica
 * under it is not, so every call into it happens on the frame thread; a link
 * thread pops from an outbox and pushes to an inbox, both under `rt.mu`.
 */
#include "app/lan_internal.hpp"
#include "app/reliability_log.hpp"  // the member's view of each server it dials

#ifdef HORMIGA_HAVE_NET

#include "voidpalabra/references.hpp"

#include <cJSON.h>

#include <sodium.h>

#include <map>
#include <system_error>
#include <thread>

namespace fs = std::filesystem;
using namespace lan_detail;

namespace {

fs::path maiz_replica_path(const std::string& database) {
    return hormiga::profile::dir() / "replicas" / (database + ".maiz");
}

/* An asset's ADDRESS is the sha256 in its filename, and the file it names is
 * `assets/<anything>-<address>.<ext>`. `ingest_asset` writes that name from
 * 0.1.5 on (app.cpp); a file ingested by an older version carries an 8-hex FNV
 * name, is not an address, and so is never asked for -- which is exactly the
 * behaviour those databases have today. */
fs::path asset_for_address(const fs::path& dir, const std::string& address) {
    std::error_code ec;
    if (address.size() != 64 || !fs::is_directory(dir, ec)) return {};
    for (const auto& e : fs::directory_iterator(dir, ec)) {
        if (!e.is_regular_file(ec)) continue;
        if (e.path().filename().string().find(address) != std::string::npos) return e.path();
    }
    return {};
}

}  // namespace

/* ── the network, opened once per database ──────────────────────────────────── */

bool LanRuntime::net_open(HormigaApp& app) {
    LanRuntime& rt = of(app);
    const std::string db = database_id(app, true);
    if (rt.net && rt.net_for == db) return true;

    voidpalabra::Replica replica;
    const std::string bytes = slurp(maiz_replica_path(db));
    std::string why;
    bool ok = bytes.empty()
                  ? voidpalabra::Replica::create(hormiga::lan::random_id("hz-"), replica, &why)
                  : voidpalabra::Replica::from_bytes(bytes, replica, &why);
    if (!ok) {
        app.log.push_back({"error", "sync", "this database's sync record will not open: " + why});
        return false;
    }
    /* A JOINED DATABASE'S FIRST REPLICA starts from the host's history (the
     * seed the copy carried), under this device's own new id, so a rune the
     * host deleted between the copy and the first sync stays deleted
     * (2026-12-20: until now only the 0.1.4 path read it, and a station never). */
    if (bytes.empty()) {
        const fs::path seed = hormiga::find_key_file(kSyncSeedFile, app.key_dirs());
        std::error_code sec;
        if (!seed.empty() && fs::is_regular_file(seed, sec)) {
            voidpalabra::Doc d;
            d.root = cJSON_Parse(slurp(seed).c_str());
            std::string mwhy;
            if (d.root && replica.merge(d, &mwhy) == voidpalabra::MergeResult::ok) {
                app.log.push_back({"info", "sync", "the shared history starts from the host's (network replica)"});
                /* saved before the seed goes: a replica opened again from disk
                 * must not start empty once the seed is deleted */
                const fs::path rf = maiz_replica_path(db);
                fs::create_directories(rf.parent_path(), sec);
                if (write_atomic(rf, replica.to_bytes())) fs::remove(seed, sec);
            } else {
                app.log.push_back({"warn", "sync", "the host's starting history was not usable" +
                                                       (mwhy.empty() ? std::string() : ": " + mwhy)});
            }
        }
    }

    maiz::NetOptions o;
    const fs::path replica_file = maiz_replica_path(db);
    o.persist = [replica_file](const std::string& b) {
        std::error_code ec;
        fs::create_directories(replica_file.parent_path(), ec);
        write_atomic(replica_file, b);
    };
    // THE ANTFARM TRAVELS (Q78, answered 2026-09-25): every mantle is shared,
    // and a node naming a credential file stays home (collab::device_only)
    o.share = [base = app.share_filter()](const maiz::SceneNode& n) {
        return base(n) && !hormiga::collab::device_only(n);
    };
    /* ANTFARM V2 (migration.md §6): once this database has moved to v2, the v1
     * `antfarm` mantle stops travelling, so a member still on v1 cannot change
     * what v2 members run on, and v1's graph cannot overwrite theirs. A hard
     * refusal of a v1 peer needs a version in the handshake; not built. */
    o.share_mantle = [ap = &app](const std::string& m) {
        return m != kAntfarmMantle || !hormiga::farmhost::migrated(ap->core);
    };

    /* The fields that name files: every field the glyphs give the "image"
     * editor, plus a resource's `path`. A contact's and an organization's
     * picture is `avatar`, which was missing until 2026-09-25, so no picture
     * on a contact ever crossed between members (the author: "images can't be
     * shared"); `photo` stays for databases that used it. Anything else stays a
     * string nobody fetches. */
    for (const char* field : {"content.path", "content.photo", "content.avatar", "content.image", "content.cover",
                              "content.portrait", "content.poster"})
        o.files.references.fields[field] = voidpalabra::sha256_hex_anywhere();
    HormigaApp* ap = &app;
    const fs::path assets = app.assets_dir();   // the database's folder, resolved once
    o.files.have = [assets](const std::string& address) {
        return !asset_for_address(assets, address).empty();
    };
    o.files.read = [assets](const std::string& address, std::string& out) {
        const fs::path p = asset_for_address(assets, address);
        if (p.empty()) return false;
        out = slurp(p);
        return !out.empty();
    };
    o.files.store = [ap, assets](const std::string& address, const std::string& data) {
        /* Palabra verified the bytes against the address before this is called.
         * The name keeps the address, because that is what makes it findable
         * again; the extension is whatever the document's path said. */
        std::error_code ec;
        fs::create_directories(assets, ec);
        write_atomic(assets / (address + ".bin"), data);
        ap->log.push_back({"info", "sync", "a file arrived from a member (" +
                                               address.substr(0, 8) + ")"});
    };
    // sign/verify stay empty: the room key is the trust boundary today, and the
    // author's decision above is scoped to the LAN because of it.

    rt.net = std::make_unique<maiz::Network>(app.core, std::move(replica), std::move(o));
    rt.net_for = db;
    rt.net->settings() = app.net_settings;
    return true;
}

void LanRuntime::net_close(LanRuntime& rt) {
    {
        std::lock_guard<std::mutex> lk(rt.mu);
        if (std::getenv("HORMIGA_SYNC_TRACE") && !rt.link_io.empty())
            rt.thread_log.push_back({"info", "sync: the network closed with " + std::to_string(rt.link_io.size()) +
                                                 " link(s) open"});
        rt.link_io.clear();
    }
    rt.net.reset();
    rt.net_for.clear();
}

/* ── the frame thread's half ────────────────────────────────────────────────── */

void LanRuntime::net_tick(HormigaApp& app, double now) {
    LanRuntime& rt = of(app);
    if (!rt.net) return;
    const maiz::NetMillis ms = (maiz::NetMillis)(now * 1000.0);

    // what the links received since the last frame
    std::vector<std::pair<std::string, std::string>> arrived;
    {
        std::lock_guard<std::mutex> lk(rt.mu);
        for (auto& [link, io] : rt.link_io) {
            for (auto& frame : io.in) arrived.push_back({link, std::move(frame)});
            io.in.clear();
        }
    }
    for (auto& [link, frame] : arrived) rt.net->receive(link, frame, ms);

    rt.net->settings().send = app.net_settings.send;
    rt.net->settings().show = app.net_settings.show;
    rt.net->settings().cautious_files = app.net_settings.cautious_files;
    rt.net->tick(ms, maiz::selection_ids(app.scene, app.ed.selection), app.surfaces);

    /* ── FRAMES GO ONLY TO A LINK SOMEBODY IS CARRYING (2026-09-20) ──────────
     *
     * This used to be `rt.link_io[o.link]`, and `operator[]` CREATES. A link
     * thread that had finished erased its entry, the next frame put an empty one
     * back, and that ghost was enough to convince `net_links` a link existed:
     * it never dialled that member again, and `Network` was handed frames
     * nobody could send. Two devices stayed present to each other and exchanged
     * nothing for the rest of the session -- which is exactly what the author
     * saw between two real machines, and what a test shorter than one link's
     * lifetime cannot see. Dropping a frame is safe: Palabra's session resends
     * what a peer has not acknowledged once the link is rebuilt. */
    auto outgoing = rt.net->take_outgoing();
    std::size_t dropped = 0;
    if (!outgoing.empty()) {
        std::lock_guard<std::mutex> lk(rt.mu);
        for (auto& o : outgoing) {
            auto it = rt.link_io.find(o.link);
            if (it == rt.link_io.end() || !it->second.carrying) { ++dropped; continue; }
            if (std::getenv("HORMIGA_SYNC_TRACE"))
                std::fprintf(stderr, "[sync] frame of %zu bytes to %s\n", o.frame.size(), o.link.c_str());
            it->second.out.push_back(std::move(o.frame));
        }
    }
    if (dropped)
        app.log.push_back({"info", "sync",
                           std::to_string(dropped) + " frame(s) had no link; it will be rebuilt"});
    static const bool trace = std::getenv("HORMIGA_SYNC_TRACE") != nullptr; // a harness reads it
    for (const auto& n : rt.net->take_notes()) {
        app.log.push_back({n.level, "sync", n.link.empty() ? n.text : n.text + " (" + n.link + ")"});
        if (trace) std::fprintf(stderr, "[%s] sync: %s (%s)\n", n.level.c_str(), n.text.c_str(), n.link.c_str());
    }
    /* A STATION NAMES ITS CONFLICTS (2026-12-20): nobody sits at a station to
     * open the conflict panel, so its log says where each one is: the mantle,
     * the rune's name and the field, never the values. Once per change. */
    if (rt.station_mode.load()) {
        static std::map<const LanRuntime*, std::string> shown;
        std::string sig;
        const auto rows = rt.net->conflicts();
        for (const auto& c : rows) sig += c.id + ";";
        if (shown[&rt] != sig) {
            shown[&rt] = sig;
            for (const auto& c : rows)
                app.log.push_back({"warn", "sync", "conflict: " + c.kind + " in " + c.mantle + ", " +
                                                       (c.rune_name.empty() ? c.rune : c.rune_name) + " " + c.field +
                                                       " (" + std::to_string(c.sides.size()) + " sides)"});
        }
    }
    if (rt.net->take_spliced()) {
        ++rt.spliced;  // a station writes its document when this moves
        /* A MERGE CHANGED THE DOCUMENT. Void Maiz splices `mantles` and
         * `glyphs` into the core we handed it, so there is no state to swap --
         * only the projection to redo. Undo history is gone by then, and must
         * be: a memento from before a peer's change would undo THEIR work. */
        app.reproject();
        if (!rt.headless) app.do_save();
        app.toast("a member's changes arrived");
    }
    /* What the beacon advertises, so a member can tell at a glance whether the
     * other device is behind: Palabra's version name over the flattened doc. */
    try {
        rt.shown_version = voidpalabra::version_name(rt.net->replica().flatten().root);
    } catch (...) {
        rt.shown_version.clear();
    }
}

/* ── one link, one thread: bytes in, bytes out ──────────────────────────────── */

namespace {

/* What a sync frame carries, read from Void Palabra's header ("VPS1", a u32
 * length, JSON), which comes before the payload and so is in the first chunk. */
std::string frame_what(const std::string& bytes) {
    if (bytes.size() < 8 || bytes.compare(0, 4, "VPS1") != 0) return "data";
    const std::uint32_t n = (std::uint32_t)(unsigned char)bytes[4] | (std::uint32_t)(unsigned char)bytes[5] << 8 |
                            (std::uint32_t)(unsigned char)bytes[6] << 16 | (std::uint32_t)(unsigned char)bytes[7] << 24;
    if (bytes.size() < 8 + (std::size_t)n) return "data";
    const std::string_view h(bytes.data() + 8, n);
    if (h.find("\"kind\":\"content\"") != std::string_view::npos) return "a file";
    if (h.find("\"kind\":\"doc\"") != std::string_view::npos) return "the database";
    return "data";
}

/* Frames smaller than this come and go faster than a bar could be read. */
constexpr std::size_t kWatchBytes = 128 * 1024;

/* ── THE ROOM, PROVEN ON THE LINK (2026-10-18) ──────────────────────────────
 *
 * A member link used to be let in on its fingerprint alone: the listener
 * checked `member_fps` and nothing else, so it never asked WHICH database the
 * device dialling it had open. A device that was a member of a test database
 * and is now in a real one, or the reverse, was still "a member", and
 * Palabra's session, which has no notion of a database, merged one into the
 * other. Now each side's first message proves it holds this database's room
 * (`database_room`, bound to the sync id), for this pair of devices (the SAS),
 * before any frame. A device in another database, or an older Hormiga, is
 * refused. */
bool prove_room(LanRuntime& rt, hormiga::sync::Session& s, const std::string& sas, const std::string& mine,
                const std::string& theirs, std::string& why) {
    std::string room;
    {
        std::lock_guard<std::mutex> lk(rt.mu);
        room = rt.link_room;
    }
    if (room.size() != 32) {
        why = "this device has no database's room open";
        return false;
    }
    /* Bound to the session's 32-byte channel binding, not the SAS (security
     * review, 2026-12-08): the SAS was a function of the two public keys, so a
     * recorded proof was a bearer token for that pair of devices for ever. */
    (void)sas;
    const std::string& b = s.channel_binding();
    if (b.size() != 32) {
        why = "the link has no channel binding";
        return false;
    }
    std::string code;
    for (unsigned char c : b) {
        code += "0123456789abcdef"[c >> 4];
        code += "0123456789abcdef"[c & 15];
    }
    s.set_timeout_ms(5000);
    s.set_deadline_ms(5000);  // for the whole proof, however slowly its bytes come (review A1)
    if (!s.send("HZL1	" + hormiga::lan::room_proof(room, code, mine), &why)) return false;
    std::string in;
    const bool got = s.receive(in, &why, 256);
    s.set_deadline_ms(0);
    if (!got) return false;
    const std::string want = "HZL1	" + hormiga::lan::room_proof(room, code, theirs);
    if (in.size() != want.size() || sodium_memcmp(in.data(), want.data(), in.size()) != 0) {
        why = "it is not in this database (another database is open there, or an older Hormiga)";
        return false;
    }
    return true;
}

} // namespace

void LanRuntime::net_pump(std::shared_ptr<LanRuntime> rt, hormiga::sync::Session* session,
                          const std::string& link, double until) {
    /* FULL DUPLEX (2026-09-25). This used to be one loop: send everything
     * queued, then read. Two members that each had a large frame to send (a
     * document, a picture) both sat in send() with nobody reading, both socket
     * buffers filled, and both sends timed out: "the connection dropped
     * mid-send", on both sides, on every rebuilt link, because Palabra resends
     * what was not acknowledged. A phone's photo guaranteed it, so pictures
     * from a phone never arrived. Now a reader thread always drains the socket
     * while this thread sends. The two halves of the stream are independent
     * (Session keeps separate send and receive states), and the reader ends
     * before the session is closed, because close() is not safe under a read. */
    session->set_timeout_ms(3000); // per chunk; a phone on weak Wi-Fi needs the air
    std::atomic<bool> done{false};
    std::string rx_err;
    std::thread reader([&] {
        while (!done && session->open()) {
            std::string in, err;
            bool watching = false;
            const hormiga::sync::Session::Progress progress = [&](std::size_t got, std::size_t) {
                if (got < kWatchBytes) return;
                std::lock_guard<std::mutex> lk(rt->mu);
                auto& t = rt->transfers[link];
                if (!watching) { // the header came in the first chunk: say what it is
                    t = {frame_what(in), 0, 0, false, now_seconds(), -1.0};
                    watching = true;
                }
                t.done = (long long)got;
            };
            if (session->receive(in, &err, hormiga::lan::kMaxSyncFrame, &progress)) {
                std::lock_guard<std::mutex> lk(rt->mu);
                if (watching) {
                    auto& t = rt->transfers[link];
                    t.done = t.total = (long long)in.size();
                    t.finished = now_seconds();
                }
                auto it = rt->link_io.find(link);
                if (it == rt->link_io.end()) break;
                it->second.in.push_back(std::move(in));
            } else if (err.find("timed out") == std::string::npos) {
                rx_err = err; // a real failure; a quiet socket is not one (peer.cpp)
                break;
            }
        }
        done = true;
    });

    std::string err;
    while (!done && now_seconds() < until) {
        std::vector<std::string> send_now;
        {
            std::lock_guard<std::mutex> lk(rt->mu);
            auto it = rt->link_io.find(link);
            if (it == rt->link_io.end()) break; // the frame thread dropped it
            send_now.swap(it->second.out);
        }
        if (send_now.empty()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(15));
            continue;
        }
        bool broken = false;
        for (const auto& frame : send_now) {
            if (frame.size() < kWatchBytes) {
                if (!session->send(frame, &err)) { broken = true; break; }
                continue;
            }
            // a big one: the Migos screen shows it moving, chunk by chunk
            {
                std::lock_guard<std::mutex> lk(rt->mu);
                rt->transfers[link] = {frame_what(frame), 0, (long long)frame.size(), true, now_seconds(), -1.0};
            }
            const hormiga::sync::Session::Progress progress = [&](std::size_t sent, std::size_t total) {
                std::lock_guard<std::mutex> lk(rt->mu);
                auto& t = rt->transfers[link];
                t.done = (long long)sent;
                t.total = (long long)total;
            };
            const bool sent = session->send(frame, &err, &progress);
            {
                std::lock_guard<std::mutex> lk(rt->mu);
                auto& t = rt->transfers[link];
                t.finished = now_seconds();
                if (!sent) t.what += " (interrupted)";
            }
            if (!sent) { broken = true; break; }
        }
        if (broken) break;
    }
    done = true;
    reader.join(); // within one receive timeout
    session->close();
    if (err.empty()) err = rx_err;
    std::lock_guard<std::mutex> lk(rt->mu);
    /* SAY WHY A LINK ENDED (2026-09-25): a link that closed in silence looked
     * exactly like one that was never needed, and a picture that never arrived
     * had nothing in any log to explain it. */
    if (!err.empty() && err.find("timed out") == std::string::npos)
        rt->thread_log.push_back({"warn", "sync: a link ended: " + err});
    else if (now_seconds() >= until)
        rt->thread_log.push_back({"info", "sync: a link reached its time limit; it will be rebuilt"});
    else if (std::getenv("HORMIGA_SYNC_TRACE"))
        rt->thread_log.push_back({"info", "sync: a link was closed from this side (" + link.substr(0, 8) + ")"});
    rt->link_io.erase(link);
}


/* ── opening and closing links ──────────────────────────────────────────────── */

/* Called every tick from the frame thread. Starts a link to each member who is
 * present and behind us or ahead of us, tells `Network` about links the
 * listener accepted, and tells it about the ones that went away.
 *
 * WHO DIALS: the lower fingerprint, the same rule the 0.1.4 exchange used. Two
 * devices that both dial would hold two sessions for one pair of replicas. */
void LanRuntime::net_links(HormigaApp& app, double now) {
    LanRuntime& rt = of(app);
    if (!rt.net) return;
    const maiz::NetMillis ms = (maiz::NetMillis)(now * 1000.0);
    const std::string mine = fingerprint(rt);
    const hormiga::sync::KeyPair keys{rt.me.public_key, rt.me.secret_key, rt.me.kem_public, rt.me.kem_secret};

    std::set<std::string> members;
    for (const auto& row : rt.member_rows)
        if (auto f = row.find("fingerprint"), l = row.find("left");
            f != row.end() && (l == row.end() || l->second.empty()))
            members.insert(f->second);

    std::vector<std::string> to_open, to_close;
    {
        std::lock_guard<std::mutex> lk(rt.mu);
        // an entry nobody is carrying is finished: close the session with it, so
        // the next tick may dial that member again
        for (auto it = rt.link_io.begin(); it != rt.link_io.end();)
            it = it->second.carrying ? std::next(it) : rt.link_io.erase(it);
        for (auto& [link, io] : rt.link_io)
            if (!io.connected) { io.connected = true; to_open.push_back(link); }
        for (const auto& s : rt.net->links())
            if (!rt.link_io.count(s.link)) to_close.push_back(s.link);
    }
    for (const auto& link : to_open) rt.net->connect(link, ms);
    for (const auto& link : to_close) rt.net->disconnect(link, ms);

    /* A STATION NEVER DIALS (2026-12-05): its members are behind routers it
     * cannot reach, and they dial it. And nobody dials a station by the
     * fingerprint rule below, because it is dialled by its line instead: two
     * dials for one pair refuse each other at both listeners. */
    std::set<std::string> station_fps;
    for (const auto& st : rt.stations) station_fps.insert(st.fingerprint);
    const bool station = rt.station_mode.load();

    // dial the members who are here and are not already carried
    for (const auto& [fp, a] : rt.present) {
        if (station || station_fps.count(fp)) continue;
        if (a.address.empty() || !members.count(fp) || !(mine < fp)) continue;
        {
            std::lock_guard<std::mutex> lk(rt.mu);
            if (rt.link_io.count(fp)) continue;
            rt.link_io[fp].carrying = true;
        }
        auto started = rt.exchange_started.find(fp);
        if (started != rt.exchange_started.end() && now - started->second < 4.0) {
            std::lock_guard<std::mutex> lk(rt.mu);
            rt.link_io.erase(fp);
            continue;
        }
        rt.exchange_started[fp] = now;
        std::thread(net_dial, app.lan, keys, a,
                    a.sync_port > 0 ? a.sync_port : hormiga::collab::kMemberSyncPort, 6, std::string(),
                    std::string(), std::string("lan"))
            .detach();
    }

    /* Dial each station this device has a line for, by its address, with a
     * backoff that doubles on each failure up to five minutes: a station that
     * is down must not cost a member a connection attempt a second. */
    if (station) return;
    const double t = now_seconds();
    for (const auto& st : rt.stations) {
        if (st.fingerprint.empty() || st.fingerprint == mine) continue;
        {
            std::lock_guard<std::mutex> lk(rt.mu);
            if (rt.link_io.count(st.fingerprint)) continue;
            if (auto b = rt.reach_backoff.find(st.fingerprint); b != rt.reach_backoff.end() && t < b->second.second)
                continue;
            rt.link_io[st.fingerprint].carrying = true;
        }
        hormiga::lan::Activity a;
        a.fingerprint = st.fingerprint;
        a.user = st.label.empty() ? "the station " + st.host : st.label;
        a.address = st.host;
        std::thread(net_dial, app.lan, keys, a, st.port > 0 ? st.port : hormiga::collab::kMemberSyncPort, 1,
                    st.public_key, st.kem, std::string("station"))
            .detach();
    }
}

/* The dialling half: reach the peer, prove it is who the beacon said, then move
 * bytes until the round goes quiet. Nothing here touches `Network`. */
void LanRuntime::net_dial(std::shared_ptr<LanRuntime> rt, hormiga::sync::KeyPair keys,
                          hormiga::lan::Activity peer, int port, int tries, std::string pin,
                          std::string kem_pin, std::string kind) {
    hormiga::sync::Session s;
    std::string pk, sas, err;
    /* PATIENTLY, for a peer on the LAN: until 0.5.2 its listener rebound
     * between accepts, so a dial that landed in that window was refused and
     * meant nothing, and a member on an older Hormiga still does. A station's
     * listener never rebinds, so it gets one try and the backoff. */
    bool ok = false;
    double handshake_ms = 0.0;
    for (int i = 0; i < tries && !ok; ++i) {
        const double t0 = now_seconds();
        ok = s.connect(peer.address, (std::uint16_t)port, keys, pk, sas, &err);
        handshake_ms = (now_seconds() - t0) * 1000.0;
        if (!ok && i + 1 < tries) std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
    const std::string link = peer.fingerprint;
    auto failed = [&](const std::string& line) {
        hormiga::reliability::note_seen(link, kind, false);  // this member's view (reliability.md §2)
        std::lock_guard<std::mutex> lk(rt->mu);
        rt->thread_log.push_back({"warn", line});
        rt->link_io.erase(link);
        auto& b = rt->reach_backoff[link];
        b.first = std::min(b.first + 1, 7);
        b.second = now_seconds() + std::min(300.0, 5.0 * (1 << (b.first - 1)));
    };
    if (!ok) return failed("sync: could not reach " + peer.user + ": " + err);
    if (hormiga::sync::fingerprint_of(pk) != link ||
        (!pin.empty() && (pin.size() != pk.size() || sodium_memcmp(pin.data(), pk.data(), pk.size()) != 0)) ||
        (!kem_pin.empty() && kem_pin != hormiga::sync::kem_fingerprint_of(s.peer_kem_key())) ||
        !kem_matches(*rt, link, s.peer_kem_key()))
        return failed("sync: the device at " + peer.address + " is not " + peer.user + " - nothing sent");
    if (std::string why; !prove_room(*rt, s, sas, hormiga::sync::fingerprint_of(keys.public_key), link, why)) {
        s.close();
        return failed("sync: " + peer.user + " was not let in: " + why + " - nothing sent");
    }
    s.keep_alive();
    hormiga::reliability::note_seen(link, kind, true);
    {
        std::lock_guard<std::mutex> lk(rt->mu);
        rt->reach_backoff.erase(link);
        rt->thread_log.push_back({"info", "sync: reached " + peer.user + ", carrying frames"});
        /* The sealed handshake is two round trips (keys out, keys back, then the
         * proof), so half of it is this link's ping, near enough to show. */
        rt->link_ms[link] = handshake_ms * 0.5;
    }
    net_pump(rt, &s, link, now_seconds() + 600.0);
}

/* The listening half. A link is accepted only from a member of this database;
 * the frame thread learns about it from `link_io` and opens the session side.
 *
 * ONE SOCKET, BOUND ONCE (2026-12-05, station review B1/B2). It used to bind,
 * accept one connection, close and bind again, and run the handshake on this
 * thread with no deadline: one silent connection from anywhere held the port.
 * Now this thread only accepts. Each connection gets its own thread, a
 * five-second greeting, and a slot under the listener's limits; the session
 * moves on into the pump there, so neither a slow proof nor a long link
 * holds the port. */
void LanRuntime::net_listen(std::shared_ptr<LanRuntime> rt, hormiga::sync::KeyPair keys, int port) {
    hormiga::sync::Listener::Limits limits;
    if (const char* e = std::getenv("HORMIGA_HANDSHAKES"))  // a station's profile (server/station.cpp)
        if (const int n = std::atoi(e); n > 0 && n <= 4096) limits.in_flight = n;
    /* Links carried at once, after the room is proven: a station's profile
     * sets it (links: 8 / 32 / 256). Without a cap, one holder of the room key
     * (a removed member, until rotation) could open a link per made-up key. */
    std::size_t max_links = 256;
    if (const char* e = std::getenv("HORMIGA_LINKS"))
        if (const int n = std::atoi(e); n > 0 && n <= 4096) max_links = (std::size_t)n;
    hormiga::sync::Listener listener;
    std::string err;
    bool said = false;
    while (rt->listening && !listener.open((std::uint16_t)port, &err, limits)) {
        if (!said) {  // this listener's previous life, or another program, still holds it
            std::lock_guard<std::mutex> lk(rt->mu);
            rt->thread_log.push_back({"warn", "sync: " + err + "; trying again every second"});
            said = true;
        }
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    const std::string mine = hormiga::sync::fingerprint_of(keys.public_key);
    while (rt->listening) {
        hormiga::sync::Accepted in;
        if (!listener.wait(in, 1000, &err)) continue;
        /* A thread the system will not start (a station's TasksMax, or plain
         * exhaustion) throws. Uncaught, that ended the whole process, and
         * systemd restarted it for the next round (security review A1). Now
         * the connection is closed and the listener carries on. */
        try {
        std::thread([rt, keys, mine, max_links, in = std::move(in)]() mutable {
            auto carried = std::make_shared<hormiga::sync::Session>();
            std::string pk, sas, why;
            const std::string from = in.address;
            if (!carried->adopt(std::move(in), keys, pk, sas, &why)) return;  // a stranger, or silence
            const std::string link = hormiga::sync::fingerprint_of(pk);
            {
                std::lock_guard<std::mutex> lk(rt->mu);
                const bool admitted = rt->admit_by_room ? !rt->left_fps.count(link) : rt->member_fps.count(link) > 0;
                if (!admitted || rt->link_io.count(link)) return;  // a cheap refusal; nothing is reserved yet
                /* a row that pins a post-quantum key admits only its holder */
                if (auto k = rt->member_kems.find(link);
                    k != rt->member_kems.end() && k->second != hormiga::sync::kem_fingerprint_of(carried->peer_kem_key())) {
                    rt->thread_log.push_back({"warn", "sync: a device at " + from + " named a member's key but not "
                                                      "that member's post-quantum key - refused"});
                    return;
                }
            }
            /* ── NOTHING IS RESERVED FOR A KEY UNTIL ITS HOLDER PROVES THE ROOM
             * (2026-12-08). The greeting carries a public key and proves nothing
             * about it, and every member's key crosses the network in the clear.
             * Reserving `link_io[fingerprint]` before the proof let a stranger who
             * had seen a member's key hold that member's place and stall: the real
             * member was turned away for as long as the stall lasted (security
             * review A2). The proof needs the session keys, so only the key's
             * holder can pass it. */
            if (!prove_room(*rt, *carried, sas, mine, link, why)) {
                carried->close();
                std::lock_guard<std::mutex> lk(rt->mu);
                rt->thread_log.push_back({"warn", "sync: a device at " + from + " was not let in: " + why});
                return;
            }
            {
                std::lock_guard<std::mutex> lk(rt->mu);
                if (rt->link_io.count(link)) return;  // it got there first by another connection
                if (rt->link_io.size() >= max_links) {
                    rt->thread_log.push_back({"warn", "sync: a member at " + from + " was turned away: " +
                                                          std::to_string(max_links) + " links are already carried"});
                    return;
                }
                rt->link_io[link].carrying = true;
            }
            carried->release_slot();  // proven: no longer counted as a handshake
            carried->keep_alive();
            hormiga::reliability::note_inbound(from);  // from beyond the LAN: reachable (reliability.md §2)
            {
                std::lock_guard<std::mutex> lk(rt->mu);
                rt->thread_log.push_back(
                    {"info", rt->member_fps.count(link)
                                 ? std::string("sync: a member connected, carrying frames")
                                 : "sync: a device that is not in this station's members list proved the room (" +
                                       link.substr(0, 12) + "), carrying frames"});
            }
            net_pump(rt, carried.get(), link, now_seconds() + 600.0);
        }).detach();
        } catch (const std::system_error&) {
            std::lock_guard<std::mutex> lk(rt->mu);
            rt->thread_log.push_back({"warn", "sync: a connection was closed: no thread could be started for it"});
        }
    }
}

#endif  // HORMIGA_HAVE_NET
