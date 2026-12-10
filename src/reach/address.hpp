// Address classification and the reachability ladder for the server screen.
// The screen needs a clear reason for every path, so the kinds are explicit.
#pragma once

#include <string>
#include <vector>

namespace hormiga::reach {

enum class AddressKind { invalid, unspecified, loopback, link_local, private_v4, shared_cgnat, unique_local_v6,
                         documentation, multicast, global_v4, global_v6 };

AddressKind classify(const std::string& text);
const char* kind_name(AddressKind k);
bool is_public(AddressKind k);

struct Observations {
    std::vector<std::string> local_addresses;
    std::string router_external;
    bool router_mapping_answered = false;
    bool router_mapping_allowed = false;
    std::string seen_from_outside;
    bool reachable_from_outside = false;
};

struct Way {
    std::string id;
    bool works = false;
    std::string why;
};

std::vector<Way> ladder(const Observations& o);

} // namespace hormiga::reach
