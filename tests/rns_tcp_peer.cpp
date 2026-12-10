/* rns_tcp_peer.cpp — one Reticulum node over sync/rns_tcp, for rns_tcp_interop.py.
 *
 * Palabra's node is one per process, so every peer in a test is its own
 * process. Roles:
 *   echo    announce a destination (app data "echo") and send back every message
 *   client  open a link to the first destination announcing "echo", send a
 *           message (--size bytes: past one packet it goes as a Resource) and
 *           require the same bytes back: prints "RESULT ok"
 *   entry   a transport node with no destination of its own: the stand-in for a
 *           public entry point, or a station with an open port
 *
 *   hormiga_rns_tcp_peer <role> --dir D [--connect host:port]... [--listen PORT]
 *                        [--transport] [--seconds N] [--size BYTES] [--log 0-5]
 */
#include "sync/rns_tcp.hpp"
#include "voidpalabra/reticulum.hpp"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

namespace rns = voidpalabra::reticulum;
using hormiga::rnstcp::Endpoint;
using hormiga::rnstcp::Tcp;

static void say(const std::string& s) {
    std::printf("%s\n", s.c_str());
    std::fflush(stdout);
}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: hormiga_rns_tcp_peer echo|client|entry --dir D ...\n");
        return 2;
    }
    const std::string role = argv[1];
    std::string dir;
    std::vector<Endpoint> connect;
    int listen = -1, seconds = 30, log = 1;
    std::size_t size = 64;
    bool transport = role == "entry";
    for (int i = 2; i < argc; ++i) {
        const std::string a = argv[i];
        auto next = [&]() -> std::string { return i + 1 < argc ? argv[++i] : ""; };
        if (a == "--dir") dir = next();
        else if (a == "--connect") {
            Endpoint e;
            std::string why;
            if (!hormiga::rnstcp::parse_endpoint(next(), e, &why)) {
                say("RESULT fail --connect: " + why);
                return 1;
            }
            connect.push_back(e);
        } else if (a == "--listen") listen = std::atoi(next().c_str());
        else if (a == "--transport") transport = true;
        else if (a == "--seconds") seconds = std::atoi(next().c_str());
        else if (a == "--size") size = (std::size_t)std::atol(next().c_str());
        else if (a == "--log") log = std::atoi(next().c_str());
    }

    rns::Node& node = rns::Node::instance();
    rns::Options o;
    o.storage_dir = dir;
    o.app_name = "voidpalabra";
    o.aspects = "sync";
    o.transport = transport;
    o.log_level = log;
    o.announce_data = role == "echo" ? "echo" : "";
    std::string why;
    if (!node.start(o, &why)) {
        say("RESULT fail start: " + why);
        return 1;
    }
    say("DEST " + node.destination());

    Tcp tcp(node);
    for (const auto& e : connect) tcp.add_client(e);
    if (listen >= 0) {
        if (!tcp.listen(listen, {}, &why)) {
            say("RESULT fail listen: " + why);
            return 1;
        }
        say("LISTEN " + std::to_string(tcp.port()));
    }

    std::string message;
    for (std::size_t i = 0; i < size; ++i) message.push_back((char)('a' + (i * 7 + i / 13) % 26));
    std::string link;
    bool opened = false;
    const auto start = std::chrono::steady_clock::now();
    auto last_announce = start - std::chrono::seconds(10);
    int echoed = 0;
    std::vector<rns::Event> events;

    while (std::chrono::steady_clock::now() - start < std::chrono::seconds(seconds)) {
        node.loop();
        tcp.pump();
        const auto now = std::chrono::steady_clock::now();
        if (role == "echo" && now - last_announce > std::chrono::seconds(1)) {
            bool any_up = false;
            for (const auto& s : tcp.stats()) any_up = any_up || s.up;
            if (any_up) {
                node.announce();
                last_announce = now;
            }
        }
        events.clear();
        node.poll(events);
        for (const auto& e : events) {
            using T = rns::Event::Type;
            if (e.type == T::announce && role == "client" && !opened &&
                e.bytes.find("echo") != std::string::npos) {
                say("HEARD " + e.destination);
                opened = node.open(e.destination, &why);
                if (!opened) say("ERROR open: " + why);
            } else if (e.type == T::link_established) {
                say("LINK " + e.link);
                if (role == "client") {
                    link = e.link;
                    if (!node.send(link, message, &why)) say("ERROR send: " + why);
                }
            } else if (e.type == T::data) {
                if (role == "echo") {
                    node.send(e.link, e.bytes);
                    say("ECHOED " + std::to_string(e.bytes.size()));
                    ++echoed;
                } else if (role == "client") {
                    if (e.bytes == message) {
                        for (const auto& s : tcp.stats())
                            say("STAT " + s.name + " up=" + (s.up ? "1" : "0") + " in=" + std::to_string(s.bytes_in) +
                                " out=" + std::to_string(s.bytes_out));
                        say("RESULT ok " + std::to_string(message.size()) + " bytes back");
                        return 0;
                    }
                    say("RESULT fail the echo differs (" + std::to_string(e.bytes.size()) + " bytes)");
                    return 1;
                }
            } else if (e.type == T::link_closed) {
                say("CLOSED " + e.link + " " + e.detail);
            } else if (e.type == T::error) {
                say("ERROR " + e.detail);
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    for (const auto& s : tcp.stats())
        say("STAT " + s.name + " up=" + (s.up ? "1" : "0") + " in=" + std::to_string(s.bytes_in) +
            " out=" + std::to_string(s.bytes_out) + (s.last_error.empty() ? "" : " last_error=" + s.last_error));
    if (role == "client") {
        say("RESULT fail no echo in " + std::to_string(seconds) + " s");
        return 1;
    }
    say(role == "echo" ? "RESULT ok echoed " + std::to_string(echoed) : "RESULT ok");
    return 0;
}
