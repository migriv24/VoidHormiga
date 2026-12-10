/* server/transit.cpp — see transit.hpp. */
#include "server/transit.hpp"

#include <iostream>

#if __has_include("voidpalabra/reticulum.hpp")

#include "server/station.hpp"
#include "sync/rns_tcp.hpp"
#include "voidpalabra/reticulum.hpp"

#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <filesystem>
#include <string>
#include <thread>

namespace hormiga::station {

namespace rns = voidpalabra::reticulum;

int run_transit(const TransitTarget& t) {
    static std::atomic<bool> stop{false};
    std::signal(SIGTERM, [](int) { stop = true; });
    std::signal(SIGINT, [](int) { stop = true; });

    std::error_code ec;
    std::filesystem::create_directories(t.dir / "rns", ec);
    rns::Node& node = rns::Node::instance();
    rns::Options o;
    o.storage_dir = (t.dir / "rns").string();
    o.app_name = "hormiga";
    o.aspects = "transit";
    o.transport = true;  // routing for others is the whole job
    std::string why;
    if (!node.start(o, &why)) {
        std::cerr << "  [error] transit: Reticulum would not start: " << why << "\n";
        return 1;
    }

    rnstcp::Tcp tcp(node);
    rnstcp::ServerLimits limits;
    limits.transit = {t.r.transit_rate, t.r.transit_month};
    if (!tcp.listen(t.r.port, limits, &why, !t.r.open)) {
        std::cerr << "  [error] transit: cannot listen on port " << t.r.port << ": " << why << "\n";
        return 1;
    }
    for (const auto& text : t.r.entry_points) {
        rnstcp::Endpoint ep;
        if (!rnstcp::parse_endpoint(text, ep, &why)) {
            std::cerr << "  [warn] transit: entry point " << text << " skipped: " << why << "\n";
            continue;
        }
        tcp.add_client(ep);
    }
    std::cerr << "  transit: on port " << t.r.port
              << (t.r.open ? ", every interface: an entry point for anyone who reaches this port"
                           : ", loopback only: for this station's organizations")
              << "; " << t.r.entry_points.size() << " upstream entry point(s)";
    if (t.r.transit_rate > 0) std::cerr << "; carries at most " << (std::uint64_t)t.r.transit_rate << " bytes/s for others";
    if (t.r.transit_month > 0) std::cerr << " and " << t.r.transit_month << " bytes a month";
    std::cerr << "\n";
    station::notify("READY=1\nSTATUS=transit on port " + std::to_string(t.r.port));

    auto last_report = std::chrono::steady_clock::now();
    while (!stop) {
        node.loop();
        tcp.pump();
        const auto now = std::chrono::steady_clock::now();
        if (now - last_report > std::chrono::seconds(60)) {
            last_report = now;
            int in = 0, up = 0;
            for (const auto& s : tcp.stats()) {
                in += s.inbound && s.up;
                up += !s.inbound && s.up;
            }
            const rnstcp::Totals tot = tcp.totals();
            const std::string line = std::to_string(in) + " connection(s) in, " + std::to_string(up) + "/" +
                                     std::to_string(t.r.entry_points.size()) + " upstream; took in " +
                                     std::to_string(tot.taken_this_month) + " bytes from the internet this month (" +
                                     std::to_string(tot.taken_in) + " since it started); refused " +
                                     std::to_string(tcp.refused()) + " connection(s); dropped " +
                                     std::to_string(tot.dropped_announces) + " announce(s) and " +
                                     std::to_string(tot.dropped_path_requests) + " path request(s) over the rate";
            std::cerr << "  transit: " << line << "\n";
            station::notify("STATUS=" + line);
            /* The same counters for `server transit status` (2026-12-08: the
             * CLI could start the transit and not ask how it was doing). One
             * file in its own state folder, replaced whole each minute. */
            const auto epoch = std::chrono::duration_cast<std::chrono::seconds>(
                                   std::chrono::system_clock::now().time_since_epoch())
                                   .count();
            const std::string json =
                "{\"updated\":" + std::to_string(epoch) + ",\"connections_in\":" + std::to_string(in) +
                ",\"upstream_up\":" + std::to_string(up) +
                ",\"upstream\":" + std::to_string(t.r.entry_points.size()) +
                ",\"taken_this_month\":" + std::to_string(tot.taken_this_month) +
                ",\"taken_since_start\":" + std::to_string(tot.taken_in) +
                ",\"refused\":" + std::to_string(tcp.refused()) +
                ",\"dropped_announces\":" + std::to_string(tot.dropped_announces) +
                ",\"dropped_path_requests\":" + std::to_string(tot.dropped_path_requests) + "}\n";
            const std::filesystem::path sf = t.dir / "status.json", tmp = t.dir / "status.json.writing";
            if (FILE* f = std::fopen(tmp.string().c_str(), "wb")) {
                std::fwrite(json.data(), 1, json.size(), f);
                std::fclose(f);
                std::error_code rec;
                std::filesystem::rename(tmp, sf, rec);
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    station::notify("STOPPING=1");
    tcp.close();
    std::cerr << "  transit: stopped\n";
    return 0;
}

}  // namespace hormiga::station

#else

namespace hormiga::station {
int run_transit(const TransitTarget&) {
    std::cerr << "  [error] this build has no Reticulum (Void Palabra was not found when it was built)\n";
    return 1;
}
}  // namespace hormiga::station

#endif
