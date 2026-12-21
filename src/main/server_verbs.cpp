/* main/server_verbs.cpp — see server_verbs.hpp. */
#include "main/server_verbs.hpp"

#include "platform/miga.hpp"   // `server adopt`: a joined bundle, unpacked
#include "app/reliability_log.hpp"
#include "server/station.hpp"  // the station's model and its CLI
#include "server/transit.hpp"  // `server transit`: the station on Reticulum

#include "json.hpp"

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

namespace hormiga {

namespace {
/* `--service <name>`: the Windows service this run is (station_windows.cpp). */
std::string service_arg(int argc, char** argv) {
    for (int i = 1; i + 1 < argc; ++i)
        if (std::string_view(argv[i]) == "--service") return argv[i + 1];
    return {};
}
}  // namespace

int server_verbs_main(int& argc, char**& argv, const std::filesystem::path& ship_dir) {
    /* Kept alive after the return: the rewritten argv points into them. */
    static std::vector<std::string> station_argv;
    static std::vector<char*> station_ptrs;
    /* `reliability`: this device's own record (okf/concepts/platform/
     * reliability.md). A fact about the device, not a database, so it is a
     * verb of the process like `server`, and needs no session. */
    if (argc >= 2 && std::string_view(argv[1]) == "reliability")
        return hormiga::reliability::run_cli(argc - 1, argv + 1);
    /* ── `server`: A STATION (server/station.hpp) ────────────────────────────
     * Every verb but `run` is a verb of the process, like `update`: no
     * session, no document. `run` is the one that keeps a database, so it is
     * rewritten into the session it needs, `--state <its file> effect
     * station-run ...`, with the tenant's port in the environment. */
    if (argc < 2 || std::string_view(argv[1]) != "server") return -1;
    {
        if (argc >= 5 && std::string_view(argv[2]) == "adopt") {
            /* `server adopt <tenant> <file.miga>`: a database joined on the
             * station arrives as a bundle, and the station keeps a state
             * document. Unpacked beside the bundle, where the room key and the
             * members list that came with it already are, then recorded as
             * the tenant's database. */
            const std::filesystem::path bundle = std::filesystem::absolute(argv[4]);
            const std::filesystem::path base = bundle.parent_path();
            const auto r = hormiga::miga::open(bundle, base, base / "assets");
            if (!r.ok || r.state.empty()) {
                std::cerr << "  [error] " << (r.ok ? "that is an old secrets-only file, not a database" : r.error)
                          << '\n';
                return 1;
            }
            const std::filesystem::path state = base / (bundle.stem().string() + ".state.json");
            {
                std::ofstream out(state.string() + ".writing", std::ios::binary | std::ios::trunc);
                out << r.state;
                out.close(); // the last flush can fail too: seen before the rename
                if (!out) {
                    std::cerr << "  [error] cannot write " << state.string() << '\n';
                    return 1;
                }
            }
            std::error_code rec;
            std::filesystem::rename(state.string() + ".writing", state, rec);
            if (rec) {
                std::cerr << "  [error] cannot write " << state.string() << " (" << rec.message() << ")\n";
                return 1;
            }
            std::cerr << "  unpacked " << bundle.filename().string() << ": " << r.assets << " file(s), state "
                      << state.string() << '\n';
            std::vector<std::string> set = {"server", "set", "tenant." + std::string(argv[3]) + ".state",
                                            state.string()};
            for (int i = 5; i < argc; ++i) set.push_back(argv[i]);  // --root, --json
            std::vector<char*> sp;
            for (auto& s : set) sp.push_back(s.data());
            return hormiga::station::run_cli((int)sp.size(), sp.data(), ship_dir);
        }
        if (argc >= 3 && std::string_view(argv[2]) == "transit") {
            const hormiga::station::TransitTarget tt = hormiga::station::transit_target(argc - 1, argv + 1);
            if (!tt.ok) {
                std::cerr << "  [error] " << tt.error << '\n';
                return 1;
            }
            /* `server transit status [--json]` (2026-12-08): its configuration
             * and the counters the running transit writes each minute. */
            if (argc >= 4 && std::string_view(argv[3]) == "status") {
                bool as_json = false;
                for (int i = 4; i < argc; ++i) as_json = as_json || std::string_view(argv[i]) == "--json";
                std::ifstream sf(tt.dir / "status.json", std::ios::binary);
                const nlohmann::json counters = sf ? nlohmann::json::parse(sf, nullptr, false) : nlohmann::json();
                nlohmann::json out = {{"port", tt.r.port},
                                      {"open", tt.r.open},
                                      {"entry_points", tt.r.entry_points},
                                      {"rate_bytes_per_second", tt.r.transit_rate},
                                      {"month_bytes", tt.r.transit_month},
                                      {"counters", counters.is_object() ? counters : nlohmann::json()}};
                if (as_json) {
                    std::cout << out.dump(2) << '\n';
                } else {
                    std::cerr << "  transit on port " << tt.r.port
                              << (tt.r.open ? ", every interface (an entry point)" : ", loopback only") << "; "
                              << tt.r.entry_points.size() << " upstream entry point(s)\n";
                    if (!counters.is_object())
                        std::cerr << "  no counters yet: the transit is not running, has run under a minute, or "
                                     "its folder needs sudo to read ("
                                  << (tt.dir / "status.json").string() << ")\n";
                    else
                        for (const auto& [k, v] : counters.items()) std::cerr << "  " << k << ": " << v.dump() << '\n';
                }
                return 0;
            }
            if (const std::string svc = service_arg(argc, argv); !svc.empty()) {
                std::string why;
                if (!hormiga::station::become_service(svc, why)) {
                    std::cerr << "  [error] " << why << '\n';
                    return 1;
                }
            }
            return hormiga::station::run_transit(tt);
        }
        if (argc < 3 || std::string_view(argv[2]) != "run")
            return hormiga::station::run_cli(argc - 1, argv + 1, ship_dir);
        const hormiga::station::RunTarget t = hormiga::station::run_target(argc - 1, argv + 1);
        if (!t.ok) {
            std::cerr << "  [error] " << t.error << '\n';
            return 1;
        }
        /* What this server's reliability record says about its reach: members
         * dial it by a name, and the person said its port is open. */
        hormiga::reliability::declare_reach(!t.host.empty(), t.rns_open);
        /* `--service <name>` (Windows, 2026-12-18): the Service Control
         * Manager started this, and nothing set the environment systemd's
         * unit sets on Linux, so it is set here from station.json. */
        if (const std::string svc = service_arg(argc, argv); !svc.empty()) {
            std::string why;
            if (!hormiga::station::become_service(svc, why)) {
                std::cerr << "  [error] " << why << '\n';
                return 1;
            }
            auto set_default = [](const char* k, const std::string& v) {
                if (std::getenv(k) || v.empty()) return;
#ifdef _WIN32
                _putenv_s(k, v.c_str());
#else
                setenv(k, v.c_str(), 0);
#endif
            };
            if (t.handshakes > 0) set_default("HORMIGA_HANDSHAKES", std::to_string(t.handshakes));
            if (t.links > 0) set_default("HORMIGA_LINKS", std::to_string(t.links));
        }
        /* THE ORGANIZATION'S OWN PROFILE, IN A TERMINAL TOO (2026-12-19). Until
         * now only a service was given it, so `server run` in a terminal ran
         * with the person's own profile: the key of their app, on the same
         * laptop. The join in `server guide` gives the station its own profile
         * under the organization's folder; the run must use the same one, or
         * one machine holds two copies under one identity. Its reliability
         * record lives there too, where `server status` reads it. Set by hand,
         * HORMIGA_PROFILE_DIR still wins. */
        if (!std::getenv("HORMIGA_PROFILE_DIR")) {
            const std::string prof = (t.dir / "profile").string();
#ifdef _WIN32
            _putenv_s("HORMIGA_PROFILE_DIR", prof.c_str());
#else
            setenv("HORMIGA_PROFILE_DIR", prof.c_str(), 0);
#endif
        }
        if (!std::getenv("HORMIGA_SYNC_PORT") && t.port > 0) {
            const std::string port = std::to_string(t.port);
#ifdef _WIN32
            _putenv_s("HORMIGA_SYNC_PORT", port.c_str());
#else
            setenv("HORMIGA_SYNC_PORT", port.c_str(), 0);
#endif
        }
        /* The station is on Reticulum: this organization reaches it, and its
         * members reach this organization, through the station's transit on
         * loopback (server/transit.hpp). An entry point set by hand wins. */
        if (!std::getenv("HORMIGA_RNS_CONNECT") && t.rns_port > 0) {
            const std::string to = "127.0.0.1:" + std::to_string(t.rns_port);
#ifdef _WIN32
            _putenv_s("HORMIGA_RNS_CONNECT", to.c_str());
#else
            setenv("HORMIGA_RNS_CONNECT", to.c_str(), 0);
#endif
        }
        station_argv = {argv[0], "--state", t.state.string(), "--allow-effects=station-run", "effect", "station-run", t.state.string(),
                        t.admit, t.host};
        station_ptrs.clear(); // only this call's pointers: an earlier call's strings are gone
        for (auto& a : station_argv) station_ptrs.push_back(a.data());
        argc = (int)station_ptrs.size();
        argv = station_ptrs.data();
    }
    return -1;
}

}  // namespace hormiga
