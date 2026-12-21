/* app/lan_cli.cpp — `effect profile`, `lan-offers`, `lan-share`, `lan-join`:
 * the same runtime the windows use, driven from a terminal. */
#include "sync/pin_words.hpp"  // a join code as three words
#include "app/plaza_live.hpp"
#include "domain/look.hpp"
#include "json.hpp"
#include "app/lan_internal.hpp"
#include "app/farm_host.hpp"
#include "domain/reliability_graph.hpp"        // the station's own profile rune, and what it publishes
#include "app/reliability_log.hpp"  // a clean stop is a shutdown, not a crash
#include "server/station.hpp"  // systemd's notify socket, for station-run
#include "sync/rns_tcp.hpp"     // rns-entry checks what it writes

#include <atomic>
#include <cmath>
#include <cctype>
#include <iostream>
#include <csignal>
#include <sstream>
#include <thread>

namespace fs = std::filesystem;
using namespace lan_detail;

/* ── the CLI ────────────────────────────────────────────────────────────────── */

int LanRuntime::cli(HormigaApp& app, std::string_view op, const std::vector<std::string>& args,
                    const std::string& state_json, std::string& value) {
    LanRuntime& rt = of(app);
    auto arg = [&](std::size_t i) { return i < args.size() ? args[i] : std::string(); };
    auto seconds = [&](std::size_t i, int d) {
        const int v = std::atoi(arg(i).c_str());
        return v > 0 ? v : d;
    };
    auto now = [] {
        return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
    };
    if (op == "profile") {
        for (std::size_t i = 0; i + 1 < args.size(); i += 2) {
            if (args[i] == "username") rt.me.username = args[i + 1];
            else if (args[i] == "color") rt.me.color = args[i + 1];
        }
        if (!args.empty()) hormiga::profile::save(rt.me);
        std::cerr << "  profile folder: " << u8(hormiga::profile::dir()) << "\n"
                  << "  username: " << hormiga::profile::display_name(rt.me) << "\n"
                  << "  colour: " << rt.me.color << "\n"
                  << "  key fingerprint: " << fingerprint(rt) << "\n"
                  << "  post-quantum key fingerprint: " << hormiga::sync::kem_fingerprint_of(rt.me.kem_public)
                  << "\n";
        for (const auto& f : hormiga::profile::device_facts({{"Void Core", std::string(maiz::Core::core_version())}}))
            std::cerr << "  " << f.label << ": " << f.value << "\n";
        value = rt.me.username;
        return 0;
    }

    /* A throwaway app whose core is nobody's host: the CLI reads the document and
     * shares it; effects are answered by the CLI itself. */
    app.core = maiz::Core(state_json);  // NO HOST SEAMS: see the comment above
    if (app.on_register_glyphs) app.on_register_glyphs(app.core);
    app.reproject();

    if (op == "plaza-near") {
        /* The open plaza for a while (plaza.md §3): my beacon on the air, what
         * is heard of others put back into cards and placed relative to me.
         * Prints the square; with `json`, as JSON on stdout (value), with each
         * pair's distance, measured or read off the layout. */
        rt.headless = true;
        const bool as_json = std::find(args.begin(), args.end(), "json") != args.end();
        const double end = now() + seconds(0, 12);
        std::string why;
        if (!hormiga::plazalive::start(app, &why)) {
            std::cerr << "  [error] " << why << "\n";
            return 1;
        }
        while (now() < end) {
            hormiga::plazalive::tick(app);
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
        const auto q = hormiga::plazalive::snapshot();
        hormiga::plazalive::stop(app);
        namespace sqr = hormiga::plaza::square;
        nlohmann::json people = nlohmann::json::array(), pairs = nlohmann::json::array();
        for (const auto& p : q.people) {
            people.push_back({{"sid", p.sid}, {"me", p.me}, {"name", p.card.name}, {"kind", sqr::kind_name(p.card.kind)},
                              {"look", hormiga::avatar::look_hex(p.card.look)}, {"serves", p.card.serves},
                              {"x", p.x}, {"y", p.y}, {"meters", p.meters}, {"sigma", p.sigma},
                              {"heard_by_me", p.heard_by_me}, {"rssi", p.rssi}, {"card_whole", p.card_whole}});
            if (!as_json)
                std::cerr << "  " << (p.me ? "me  " : "    ") << (p.card.name.empty() ? "(name not heard yet)" : p.card.name)
                          << " · " << sqr::kind_name(p.card.kind)
                          << (p.me ? std::string() : "  about " + std::to_string((int)std::lround(p.meters)) + " m" +
                                                         (p.heard_by_me ? "" : " (placed through a neighbour)"))
                          << "\n";
        }
        for (std::size_t i = 0; i < q.people.size(); ++i)
            for (std::size_t j = i + 1; j < q.people.size(); ++j)
                if (auto d = hormiga::plazalive::distance(q.people[i].sid, q.people[j].sid))
                    pairs.push_back({{"a", q.people[i].sid}, {"b", q.people[j].sid}, {"meters", d->meters},
                                     {"sigma", d->sigma}, {"measured", d->measured}});
        if (!as_json)
            std::cerr << "  " << q.people.size() - (q.people.empty() ? 0 : 1) << " around, " << q.heard << " heard"
                      << (q.engine ? "" : " (placed by my own readings only: this build has no Void Buzz)") << "\n";
        value = nlohmann::json{{"me", q.my_sid}, {"people", people}, {"pairs", pairs}, {"heard", q.heard},
                               {"engine", q.engine}}.dump();
        return 0;
    }
    if (op == "lan-stay") {
        /* Present and in sync for a while (lan-sharing.md §3b): the same tick the
         * window runs, and the merged document handed back for the CLI to write. */
        rt.headless = true;
        const double end = now() + seconds(0, 30);
        std::string last;
        /* `radio` (or HORMIGA_SIM_RADIO on a desktop): the members near by
         * Bluetooth too. The room key is read on the first tick, so the radio is
         * switched on after it. */
        bool radio = std::find(args.begin(), args.end(), "radio") != args.end() ||
                     std::getenv("HORMIGA_SIM_RADIO") != nullptr;
        while (now() < end) {
            if (radio && !rt.room_key.empty()) {
                std::string why;
                if (!radio_switch(app, kRadioBle, true, &why)) std::cerr << "  [warn] radio: " << why << "\n";
                else std::cerr << "  " << radio_status(app) << "\n";
                radio = false;
            }
            tick(app, now());
            apply_incoming(app);
            {
                std::lock_guard<std::mutex> lk(rt.mu);
                for (const auto& [lvl, msg] : rt.thread_log) std::cerr << "  [" << lvl << "] " << msg << "\n";
                rt.thread_log.clear();
            }
            for (const auto& e : app.log)
                if (e.op == "sync" || e.op == "share")
                    std::cerr << "  [" << e.level << "] " << e.op << ": " << e.msg << "\n";
            app.log.clear();
            if (rt.synced_note != last) std::cerr << "  " << (last = rt.synced_note) << "\n";
            // Reticulum over a radio is pumped every tick; a slow tick is a slow link
            std::this_thread::sleep_for(std::chrono::milliseconds(radio_on(app, kRadioBle) || net_active(app) ? 10 : 200));
        }
        hormiga::reliability::clean_stop();
        std::cerr << "  present: " << rt.present.size() << ", conflicts: " << rt.conflicts.size() << "\n";
        for (const auto& c : rt.conflicts) {
            std::cerr << "    conflict " << c.kind << " at " << c.mantle << "/" << c.rune << " field " << c.field;
            for (const auto& side : c.sides) std::cerr << " [" << side << "]";
            std::cerr << "\n";
        }
        value = app.core.export_state();
        return 0;
    }
    if (op == "station-run") {
        /* THE STATION (okf/concepts/platform/station.md): `lan-stay` with no
         * end. It never dials (members dial it), admits by the room unless
         * told `registry` (Q158), writes the document a moment after each
         * merge that changed it (the replica is saved before anything leaves,
         * so a crash loses nothing synced), and tells systemd it is alive. It
         * stops on SIGTERM or SIGINT, after a last write.
         *
         * Args: <state file> [room|registry] [host the members dial]. */
        const std::string write_to = arg(0), host = arg(2);
        if (write_to.empty()) {
            std::cerr << "  [error] station-run needs the state file it keeps\n";
            return 1;
        }
        rt.headless = true;
        rt.station_mode = true;
        rt.admit_by_room = arg(1) != "registry";
        std::atomic<bool>& stop = hormiga::station::stop_flag(); // SIGTERM, SIGINT, or the Windows service's Stop
        hormiga::station::catch_stop_signals();

        std::string key_hex;
        for (unsigned char ch : rt.me.public_key) {
            static const char* hx = "0123456789abcdef";
            key_hex += hx[ch >> 4];
            key_hex += hx[ch & 15];
        }
        const int port = member_sync_port(hormiga::collab::share_settings(project(app.core, kAntfarmMantle)).port);
        std::cerr << "  station: " << database_id(app, false) << ", listening on port " << port << " ("
                  << (rt.admit_by_room ? "admits any device that proves the room and has not left"
                                       : "admits the members list only")
                  << ")\n  each member adds this station once, in Hormiga or with:\n"
                  << "    voidhormiga-cli --allow-effects=lan-station effect lan-station add " << (host.empty() ? "<this-machine's-name>" : host) << ":"
                  << port << " " << key_hex << " pq=" << hormiga::sync::kem_fingerprint_of(rt.me.kem_public) << "\n";
        hormiga::station::notify("READY=1\nSTATUS=listening on port " + std::to_string(port));

        std::uint64_t written = rt.spliced;
        double last_write = now(), last_beat = 0.0, last_publish = -1e9;
        std::string last;
        auto write_now = [&] {
            if (!write_atomic(fs::path(write_to), app.core.export_state())) {
                std::cerr << "  [error] station: could not write " << write_to << "\n";
                return;
            }
            written = rt.spliced;
            last_write = now();
        };
        /* HOW MUCH THIS STATION CAN BE COUNTED ON (reliability.md §4, phase
         * 3): its profile rune and its six measures, published into the one
         * database it holds, when it starts and hourly. Only what moved is
         * written, so a steady station writes about once a week. */
        auto publish = [&] {
            hormiga::farmhost::SelfFacts me = hormiga::farmhost::this_device(false);
            me.device = "station";
            const auto cmds = hormiga::farmhost::network_self_commands(app.core, me, true);
            if (cmds.empty()) return;
            const maiz::Result r = app.dispatch_and_reproject(maiz::compile_commit(cmds));
            std::cerr << "  station: " << (r.ok ? "published how much it can be counted on (" +
                                                      std::to_string(cmds.size()) + " command(s))"
                                                : "could not publish its reliability: " + r.text())
                      << "\n";
            if (r.ok) write_now();  // its copy holds it now, not only after the next merge
        };
        while (!stop) {
            const double t = now();
            tick(app, t);
            apply_incoming(app);
            {
                std::lock_guard<std::mutex> lk(rt.mu);
                for (const auto& [lvl, msg] : rt.thread_log) std::cerr << "  [" << lvl << "] " << msg << "\n";
                rt.thread_log.clear();
            }
            for (const auto& e : app.log)
                if (e.op == "sync" || e.op == "share")
                    std::cerr << "  [" << e.level << "] " << e.op << ": " << e.msg << "\n";
            app.log.clear();
            if (rt.synced_note != last) std::cerr << "  " << (last = rt.synced_note) << "\n";
            // a burst of merges is written once, two seconds after it settles
            if (rt.spliced != written && t - last_write > 2.0) write_now();
            if (t - last_publish > 3600.0) {
                last_publish = t;
                publish();
            }
            if (t - last_beat > 10.0) {
                std::size_t links = 0;
                {
                    std::lock_guard<std::mutex> lk(rt.mu);
                    links = rt.link_io.size();
                }
                hormiga::station::notify("WATCHDOG=1\nSTATUS=" + std::to_string(links) + " member link(s)");
                last_beat = t;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(net_active(app) ? 10 : 200));
        }
        hormiga::station::notify("STOPPING=1");
        hormiga::reliability::clean_stop();
        if (rt.spliced != written) write_now();
        rt.listening = false;
        std::cerr << "  station: stopped\n";
        hormiga::station::service_stopped(0);
        value = app.core.export_state();
        return 0;
    }
#if __has_include("voidpalabra/reticulum.hpp")
    if (op == "rns-entry") {
        /* The Reticulum entry points this device dials (2026-12-07): a public
         * node, an organization's station, a friend's. One `host:port` per line
         * in the profile's rns/entry_points.txt: a fact about this device, for
         * every database on it, never stored in one. Dialed by the app and by
         * lan-stay within ten seconds of a change. */
        const fs::path file = hormiga::profile::dir() / "rns" / "entry_points.txt";
        const std::string sub = arg(0).empty() ? "list" : arg(0);
        std::vector<std::string> lines;
        {
            std::istringstream in(slurp(file));
            for (std::string l; std::getline(in, l);) {
                if (!l.empty() && l.back() == '\r') l.pop_back();
                if (!l.empty()) lines.push_back(l);
            }
        }
        hormiga::rnstcp::Endpoint ep;
        std::string why;
        if (sub == "add" || sub == "remove") {
            if (!hormiga::rnstcp::parse_endpoint(arg(1), ep, &why)) {
                std::cerr << "  [error] " << (arg(1).empty() ? "rns-entry " + sub + " <host:port>" : why) << "\n";
                return 1;
            }
        }
        if (sub == "add") {
            if (std::find(lines.begin(), lines.end(), ep.text()) != lines.end()) {
                std::cerr << "  [info] " << ep.text() << " is already here\n";
                return 0;
            }
            lines.push_back(ep.text());
        } else if (sub == "remove") {
            const std::size_t before = lines.size();
            lines.erase(std::remove(lines.begin(), lines.end(), ep.text()), lines.end());
            if (lines.size() == before) {
                std::cerr << "  [error] no entry point " << ep.text() << " here\n";
                return 1;
            }
        } else if (sub != "list") {
            std::cerr << "  [error] rns-entry add <host:port> | list | remove <host:port>\n";
            return 1;
        }
        if (sub != "list") {
            std::error_code ec;
            fs::create_directories(file.parent_path(), ec);
            std::string text;
            for (const auto& l : lines) text += l + "\n";
            if (!write_atomic(file, text)) {
                std::cerr << "  [error] could not write " << file.string() << "\n";
                return 1;
            }
        }
        for (const auto& l : lines) std::cerr << "  " << l << "\n";
        if (lines.empty()) std::cerr << "  no entry points: this device reaches members only near by\n";
        return 0;
    }
#endif
    if (op == "lan-station") {
        /* This device's way to a station, for this database: a line in its
         * keyring (`stations.txt`), never in the database, because where a
         * member can reach a station is a fact about that member's device. */
        const fs::path file = database_file(app, "stations.txt");
        if (file.empty()) {
            std::cerr << "  [error] this database has never been shared, so it has no room to sync over\n";
            return 1;
        }
        const std::string sub = arg(0).empty() ? "list" : arg(0);
        std::vector<std::string> lines;
        {
            std::istringstream in(slurp(file));
            for (std::string l; std::getline(in, l);) {
                if (!l.empty() && l.back() == '\r') l.pop_back();
                if (!l.empty()) lines.push_back(l);
            }
        }
        if (sub == "add") {
            std::string line = arg(1) + " " + arg(2);
            for (std::size_t i = 3; i < args.size(); ++i) line += " " + args[i];
            StationLine s;
            std::string why;
            if (!parse_station(line, s, why)) {
                std::cerr << "  [error] " << why << "\n";
                return 1;
            }
            if (s.public_key.empty())
                std::cerr << "  [warn] only a fingerprint: any device whose key matches its 64 bits is accepted. "
                             "The whole key (64 hex, printed by the station) pins it exactly\n";
            if (s.kem.empty())
                std::cerr << "  [warn] no pq= word: the station is not pinned by its post-quantum key, so a "
                             "device that can break X25519 could pose as it. The station prints the whole line\n";
            lines.push_back(line);
        } else if (sub == "remove") {
            const std::string who = arg(1);
            const std::size_t before = lines.size();
            lines.erase(std::remove_if(lines.begin(), lines.end(),
                                       [&](const std::string& l) {
                                           StationLine s;
                                           std::string why;
                                           return parse_station(l, s, why) &&
                                                  (s.host == who || s.fingerprint == who || s.label == who);
                                       }),
                        lines.end());
            if (lines.size() == before) {
                std::cerr << "  [error] no station " << who << " here\n";
                return 1;
            }
        } else if (sub != "list") {
            std::cerr << "  [error] lan-station add <host[:port]> <key> [pq=<32 hex>] [label] | list | remove <host|fingerprint>\n";
            return 1;
        }
        if (sub != "list") {
            std::string text;
            for (const auto& l : lines) text += l + "\n";
            if (!write_atomic(file, text)) {
                std::cerr << "  [error] cannot write " << u8(file) << "\n";
                return 1;
            }
        }
        /* best first (reliability.md §6): this device's own record of each,
         * then what each station publishes about itself, then success */
        const std::vector<StationLine> listed = read_stations(file);
        std::vector<hormiga::reliability::StationLineRef> refs;
        for (const auto& s : listed) refs.push_back({s.fingerprint, s.public_key});
        for (const auto& [i, published] :
             hormiga::reliability::rank_stations(project(app.core, hormiga::reliability::graph::kMantle), refs)) {
            const StationLine& s = listed[i];
            std::cerr << "  " << s.host << (s.port ? ":" + std::to_string(s.port) : std::string()) << "  "
                      << s.fingerprint << (s.public_key.empty() ? " (fingerprint only)" : " (key pinned)")
                      << (s.label.empty() ? "" : "  " + s.label) << "\n"
                      << [&] {  // this device's own view of it (reliability.md §2)
                             const std::string seen = hormiga::reliability::seen_sentence(s.fingerprint);
                             return seen.empty() ? std::string() : "      " + seen + "\n";
                         }()
                      << (published.empty() ? std::string() : "      " + published + "\n");
        }
        /* and whether anyone can be counted on to hold it (reliability.md §6) */
        {
            namespace gr = hormiga::reliability::graph;
            const gr::Holding h = gr::holding_of(project(app.core, gr::kMantle), hormiga::reliability::today());
            std::cerr << "  " << h.sentence << "\n";
        }
        value = std::to_string(lines.size());
        return 0;
    }
    if (op == "home") {
        for (const auto& [k, v] : home_lines(app)) std::cerr << "  " << k << ": " << v << "\n";
        value = database_id(app, false);
        return 0;
    }
    if (op == "lan-members") {
        /* The registry as this device holds it (2026-12-08: the CLI could remove
         * a member and not list one). `kem` is the post-quantum key a member
         * proved at its join; a row without one predates protocol 3 (Q180). */
        const fs::path file =
            database_file(app, hormiga::collab::membership_settings(project(app.core, kAntfarmMantle)).file);
        const bool as_json = std::find(args.begin(), args.end(), "--json") != args.end();
        json out = json::array();
        for (const auto& row : members(app, file)) {
            auto get = [&row](const char* k) {
                auto i = row.find(k);
                return i == row.end() ? std::string() : i->second;
            };
            out.push_back({{"username", get("username")}, {"fingerprint", get("fingerprint")}, {"kem", get("kem")},
                           {"role", get("role")}, {"joined", get("joined")}, {"last_seen", get("last_seen")},
                           {"left", get("left")}});
            if (!as_json)
                std::cerr << "  " << get("username") << "  " << get("fingerprint") << "  "
                          << (get("kem").empty() ? std::string("(no post-quantum pin)") : "pq " + get("kem")) << "  "
                          << (get("left").empty() ? get("role") : "left " + get("left")) << "\n";
        }
        if (out.empty() && !as_json) std::cerr << "  no member list for this database on this device\n";
        value = as_json ? out.dump(2) : std::to_string(out.size());
        return 0;
    }
    if (op == "lan-remove-member" || op == "lan-leave") {
        std::string err;
        const bool ok = op == "lan-leave" ? leave_for_good(app, err) : remove_member(app, arg(0), err);
        for (const auto& e : app.log) std::cerr << "  [" << e.level << "] " << e.op << ": " << e.msg << "\n";
        app.log.clear();
        if (!ok) {
            std::cerr << "  [error] " << err << "\n";
            return 1;
        }
        value = "ok";
        return 0;
    }
    if (op == "lan-offers") {
        rt.discovering = true;
        const double end = now() + seconds(0, 5);
        while (now() < end) {
            tick(app, now());
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
        }
        const auto found = offers(app);
        if (found.empty()) std::cerr << "  nobody is sharing a database on this network right now\n";
        for (const auto& o : found)
            std::cerr << "  " << o.db << " - shared by " << o.user << " at " << o.address << " port " << o.port
                      << (o.description.empty() ? "" : "\n      " + o.description) << "\n";
        value = std::to_string(found.size());
        return 0;
    }
    if (op == "lan-share") {
        /* `approve` ASKS (2026-12-08). It used to allow whoever connected in
         * the next two minutes, with nobody comparing the code: on a network
         * with a stranger on it, that stranger. Now the operator types the code
         * the joiner's screen shows, so allowing means having looked.
         * `approve-unverified` keeps the old behaviour for a test script on a
         * machine of its own, and says so. */
        const bool approve = std::find(args.begin(), args.end(), "approve") != args.end();
        const bool blind = std::find(args.begin(), args.end(), "approve-unverified") != args.end();
        std::string err;
        if (!start_sharing(app, err)) {
            std::cerr << "  [error] share: " << err << "\n";
            return 1;
        }
        std::cerr << "  sharing. The plan:\n";
        for (const auto& it : rt.plan.items)
            std::cerr << "    " << (it.send ? "send " : "keep ") << it.kind << "  " << it.rel << "  - " << it.why << "\n";
        for (const auto& n : rt.plan.notes) std::cerr << "    note: " << n << "\n";
        const double end = now() + seconds(0, 120);
        std::string last;
        while (now() < end) {
            tick(app, now());
            std::shared_ptr<Pending> p;
            std::string status;
            {
                std::lock_guard<std::mutex> lk(rt.mu);
                p = rt.pending;
                status = rt.host_status;
                for (const auto& [lvl, msg] : rt.thread_log) std::cerr << "  [" << lvl << "] share: " << msg << "\n";
                rt.thread_log.clear();
            }
            if (status != last) std::cerr << "  " << (last = status) << "\n";
            if (p && p->answer == 0) {
                std::cerr << "  " << p->req.user << " asks to join. Their screen should show " << p->req.sas << " ("
                          << hormiga::pinwords::code_words(p->req.sas) << ").\n";
                bool yes = false;
                if (blind) {
                    std::cerr << "  allowing WITHOUT comparing the code (approve-unverified): anyone on this "
                                 "network could have been the one let in\n";
                    yes = true;
                } else if (approve) {
                    std::cerr << "  type the code their screen shows to allow them (anything else refuses): "
                              << std::flush;
                    std::string typed;
                    std::getline(std::cin, typed);
                    std::string code;
                    for (char ch : typed)
                        if (!std::isspace((unsigned char)ch)) code += (char)std::toupper((unsigned char)ch);
                    yes = !p->req.sas.empty() && code == p->req.sas;
                    std::cerr << (yes ? "  the codes match: allowing\n"
                                      : "  the codes differ: refusing (someone else may be on the line)\n");
                } else {
                    std::cerr << "  refusing - run with `approve` to allow\n";
                }
                answer(app, yes);
            }
            if (status.find(" joined - ") != std::string::npos) break;
            std::this_thread::sleep_for(std::chrono::milliseconds(150));
        }
        stop_sharing(app);
        std::cerr << "  " << last << "\n";
        value = app.core.export_state();  // carries this database's sync id
        return last.find(" joined - ") != std::string::npos ? 0 : 1;
    }
    if (op == "lan-join") {
        Offer o;
        o.address = arg(0);
        o.port = std::atoi(arg(1).c_str());
        const fs::path dest = from_u8(arg(2));
        if (o.address.empty() || o.port <= 0 || dest.empty()) {
            std::cerr << "  usage: effect lan-join <address> <port> <folder>\n";
            return 1;
        }
        o.user = "the host";
        std::string err;
        if (!start_join(app, o, dest, err)) {
            std::cerr << "  [error] join: " << err << "\n";
            return 1;
        }
        std::string last, sas;
        const double end = now() + 300;
        while (rt.joining && now() < end) {
            {
                std::lock_guard<std::mutex> lk(rt.mu);
                if (rt.join_sas != sas)
                    std::cerr << "  code on this screen: " << (sas = rt.join_sas) << " ("
                              << hormiga::pinwords::code_words(sas) << ")\n";
                if (rt.join_status != last) std::cerr << "  " << (last = rt.join_status) << "\n";
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(150));
        }
        std::lock_guard<std::mutex> lk(rt.mu);
        // a fast join can finish between two polls; the code is still worth printing
        if (sas.empty() && !rt.join_sas.empty())
            std::cerr << "  code on this screen: " << rt.join_sas << " (" << hormiga::pinwords::code_words(rt.join_sas)
                      << ")\n";
        for (const auto& [lvl, msg] : rt.thread_log) std::cerr << "  [" << lvl << "] " << msg << "\n";
        rt.thread_log.clear();
        if (rt.joined_miga.empty()) {
            if (rt.join_error.empty()) std::cerr << "  [error] join: did not finish\n";  // else logged above
            return 1;
        }
        std::cerr << "  the database is at " << u8(rt.joined_miga) << " - open it in Void Hormiga";
        if (!rt.joined_vault.empty())
            std::cerr << " (" << rt.joined_vault.size() << " vault secret(s) arrived; the CLI does not keep them)";
        std::cerr << "\n";
        /* The right it arrived with (2026-12-09). The GUI records it in the
         * database's keyring when it opens the database (finish_join); the CLI
         * does not open it, so it says it. */
        if (!rt.joined_right.empty() && rt.joined_right != "share")
            std::cerr << "  it arrived with " << rt.joined_right
                      << ": open it in Void Hormiga to record that this device may not pass it on\n";
        value = u8(rt.joined_miga);
        return 0;
    }
    std::cerr << "  unknown LAN verb\n";
    return 1;
}
