#pragma once

#include <map>
#include <string>
#include <utility>
#include <vector>

namespace hormiga::reach::igd {

std::string ssdp_search(const std::string& search_target, int mx);

struct SsdpReply {
    bool ok = false;
    std::string location, st, usn, server;
};

SsdpReply parse_ssdp_reply(const std::string& text);

struct Url {
    std::string host;
    int port = 80;
    std::string path = "/";
};

bool parse_url(const std::string& url, Url& out);

struct Service {
    bool ok = false;
    std::string type, control_url;
};

Service find_wan_service(const std::string& device_description_xml, const std::string& location);

std::string soap_body(const std::string& service_type, const std::string& action,
                      const std::vector<std::pair<std::string, std::string>>& args);

std::string soap_request(const std::string& control_url, const std::string& service_type,
                         const std::string& action,
                         const std::vector<std::pair<std::string, std::string>>& args);

std::vector<std::pair<std::string, std::string>> add_port_mapping_args(
    int external_port, const std::string& protocol, int internal_port,
    const std::string& internal_client, const std::string& description, int lease_seconds);

std::vector<std::pair<std::string, std::string>> delete_port_mapping_args(
    int external_port, const std::string& protocol);

struct SoapReply {
    int status = 0;
    bool ok = false;
    std::map<std::string, std::string> values;
    int error_code = 0;
    std::string error_description;
};

SoapReply parse_soap_reply(const std::string& http_response);

const char* upnp_error_text(int code);

}  // namespace hormiga::reach::igd
