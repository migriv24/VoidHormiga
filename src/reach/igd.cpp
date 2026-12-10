/* reach/igd.cpp — the text side of UPnP Internet Gateway Device control: the
 * SSDP search and its replies, the router's device description, and the SOAP
 * requests and replies that add or delete a port mapping (R6 of
 * plans/reticulum-everywhere-2026-12-07.md). No sockets here: what arrives is
 * written by the router, or by anyone on the LAN pretending to be one, so every
 * parse is bounded and gives up rather than guesses.
 *
 * Written by a Void Fruta fly against tests/igd_smoke.cpp (2026-12-07); two
 * bounds were fixed on import (a chunk size that wraps, HTTP/1.0 replies). */
#include "reach/igd.hpp"

#include <algorithm>
#include <charconv>
#include <cctype>
#include <string>

namespace hormiga::reach::igd {

namespace {

std::string trim(const std::string& s) {
    size_t begin = 0;
    while (begin < s.size() && std::isspace(static_cast<unsigned char>(s[begin]))) {
        ++begin;
    }
    size_t end = s.size();
    while (end > begin && std::isspace(static_cast<unsigned char>(s[end - 1]))) {
        --end;
    }
    return s.substr(begin, end - begin);
}

std::string ascii_lower(std::string s) {
    for (char& c : s) {
        if (c >= 'A' && c <= 'Z') {
            c = static_cast<char>(c - 'A' + 'a');
        }
    }
    return s;
}

std::string xml_escape(const std::string& v) {
    std::string out;
    for (char c : v) {
        switch (c) {
            case '&': out += "&amp;"; break;
            case '<': out += "&lt;"; break;
            case '>': out += "&gt;"; break;
            case '"': out += "&quot;"; break;
            default: out += c; break;
        }
    }
    return out;
}

std::string xml_unescape(const std::string& s) {
    std::string out;
    size_t pos = 0;
    while (pos < s.size()) {
        if (s[pos] == '&') {
            size_t semi = s.find(';', pos);
            if (semi != std::string::npos) {
                std::string ent = s.substr(pos + 1, semi - pos - 1);
                if (ent == "amp") {
                    out += '&';
                    pos = semi + 1;
                    continue;
                }
                if (ent == "lt") {
                    out += '<';
                    pos = semi + 1;
                    continue;
                }
                if (ent == "gt") {
                    out += '>';
                    pos = semi + 1;
                    continue;
                }
                if (ent == "quot") {
                    out += '"';
                    pos = semi + 1;
                    continue;
                }
                if (ent == "apos") {
                    out += '\'';
                    pos = semi + 1;
                    continue;
                }
            }
        }
        out += s[pos];
        ++pos;
    }
    return out;
}

std::string build_http_url(const Url& u, const std::string& path) {
    if (u.host.empty()) {
        return "";
    }
    std::string hostpart;
    if (u.host.find(':') != std::string::npos) {
        hostpart = "[" + u.host + "]";
    } else {
        hostpart = u.host;
    }
    if (u.port != 80) {
        hostpart += ":" + std::to_string(u.port);
    }
    return "http://" + hostpart + path;
}

size_t find_open_tag(const std::string& text, const std::string& tag, size_t start) {
    const std::string needle = "<" + tag;
    size_t pos = start;
    while ((pos = text.find(needle, pos)) != std::string::npos) {
        size_t after = pos + needle.size();
        if (after >= text.size()) {
            return std::string::npos;
        }
        char c = text[after];
        if (c == '>' || std::isspace(static_cast<unsigned char>(c))) {
            return pos;
        }
        pos = after;
    }
    return std::string::npos;
}

std::string extract_element_content(const std::string& text, const std::string& tag) {
    size_t open = find_open_tag(text, tag, 0);
    if (open == std::string::npos) {
        return "";
    }
    size_t open_end = text.find('>', open);
    if (open_end == std::string::npos) {
        return "";
    }
    const std::string close_tag = "</" + tag + ">";
    size_t close = text.find(close_tag, open_end + 1);
    if (close == std::string::npos) {
        return "";
    }
    return trim(text.substr(open_end + 1, close - open_end - 1));
}

int wan_service_priority(const std::string& type) {
    if (type == "urn:schemas-upnp-org:service:WANIPConnection:2") {
        return 3;
    }
    if (type == "urn:schemas-upnp-org:service:WANIPConnection:1") {
        return 2;
    }
    if (type == "urn:schemas-upnp-org:service:WANPPPConnection:1") {
        return 1;
    }
    return 0;
}

std::string make_absolute_url(const std::string& control, const std::string& urlbase,
                              const std::string& location) {
    if (control.rfind("http://", 0) == 0) {
        return control;
    }

    std::string base = !urlbase.empty() ? urlbase : location;
    Url u;
    if (!parse_url(base, u)) {
        return "";
    }

    std::string path;
    if (!control.empty() && control[0] == '/') {
        path = control;
    } else {
        size_t slash = u.path.find_last_of('/');
        std::string dir;
        if (slash == std::string::npos) {
            dir = "/";
        } else {
            dir = u.path.substr(0, slash + 1);
        }
        path = dir + control;
    }
    return build_http_url(u, path);
}

bool parse_hex_size(const std::string& s, std::size_t& out) {
    std::string t = s;
    size_t semi = t.find(';');
    if (semi != std::string::npos) {
        t = t.substr(0, semi);
    }
    t = trim(t);
    if (t.empty()) {
        return false;
    }
    auto [ptr, ec] = std::from_chars(t.data(), t.data() + t.size(), out, 16);
    return ec == std::errc() && ptr == t.data() + t.size();
}

std::string decode_chunked(const std::string& data) {
    std::string out;
    size_t pos = 0;
    while (pos < data.size()) {
        size_t line_end = data.find("\r\n", pos);
        if (line_end == std::string::npos) {
            line_end = data.find('\n', pos);
            if (line_end == std::string::npos) {
                break;
            }
        }

        std::string line = data.substr(pos, line_end - pos);
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        std::size_t chunk_size = 0;
        if (!parse_hex_size(line, chunk_size)) {
            break;
        }
        if (chunk_size == 0) {
            break;
        }

        size_t data_start = line_end;
        if (data_start < data.size() && data[data_start] == '\r') {
            ++data_start;
        }
        if (data_start < data.size() && data[data_start] == '\n') {
            ++data_start;
        }

        // compared as a remainder: a forged size near 2^64 must not wrap the sum
        // past the check and send `pos` backwards (found importing this, 2026-12-07)
        if (data_start > data.size() || chunk_size > data.size() - data_start) {
            break;
        }
        out += data.substr(data_start, chunk_size);
        pos = data_start + chunk_size;

        if (pos + 2 <= data.size() && data[pos] == '\r' && data[pos + 1] == '\n') {
            pos += 2;
        } else if (pos < data.size() && data[pos] == '\n') {
            pos += 1;
        } else {
            break;
        }
    }
    return out;
}

void parse_leaf_elements(const std::string& xml, std::map<std::string, std::string>& out) {
    size_t pos = 0;
    while (pos < xml.size()) {
        size_t lt = xml.find('<', pos);
        if (lt == std::string::npos) {
            break;
        }
        size_t gt = xml.find('>', lt);
        if (gt == std::string::npos) {
            break;
        }

        std::string tag = xml.substr(lt + 1, gt - lt - 1);
        if (tag.empty()) {
            pos = gt + 1;
            continue;
        }
        char first = tag[0];
        if (first == '/' || first == '?' || first == '!') {
            pos = gt + 1;
            continue;
        }

        size_t space = tag.find_first_of(" \t\r\n");
        if (space != std::string::npos) {
            tag = tag.substr(0, space);
        }
        if (tag.empty()) {
            pos = gt + 1;
            continue;
        }

        bool self_closing = false;
        if (tag.back() == '/') {
            self_closing = true;
            tag.pop_back();
        }
        if (tag.empty() || self_closing) {
            pos = gt + 1;
            continue;
        }

        size_t colon = tag.find_last_of(':');
        std::string local = (colon == std::string::npos) ? tag : tag.substr(colon + 1);
        if (local.empty()) {
            pos = gt + 1;
            continue;
        }

        std::string close_tag = "</" + tag + ">";
        size_t close = xml.find(close_tag, gt + 1);
        if (close == std::string::npos) {
            pos = gt + 1;
            continue;
        }

        size_t inner_lt = xml.find('<', gt + 1);
        if (inner_lt != std::string::npos && inner_lt < close) {
            pos = gt + 1;
            continue;
        }

        std::string value = xml.substr(gt + 1, close - gt - 1);
        out[local] = trim(xml_unescape(value));
        pos = close + close_tag.size();
    }
}

bool find_element_by_local_suffix(const std::string& xml, const std::string& suffix,
                                  std::string& inner) {
    size_t pos = 0;
    while (pos < xml.size()) {
        size_t lt = xml.find('<', pos);
        if (lt == std::string::npos) {
            break;
        }
        size_t gt = xml.find('>', lt);
        if (gt == std::string::npos) {
            break;
        }

        std::string tag = xml.substr(lt + 1, gt - lt - 1);
        if (tag.empty()) {
            pos = gt + 1;
            continue;
        }
        char first = tag[0];
        if (first == '/' || first == '?' || first == '!') {
            pos = gt + 1;
            continue;
        }

        size_t space = tag.find_first_of(" \t\r\n");
        if (space != std::string::npos) {
            tag = tag.substr(0, space);
        }
        if (tag.empty()) {
            pos = gt + 1;
            continue;
        }

        bool self_closing = false;
        if (tag.back() == '/') {
            self_closing = true;
            tag.pop_back();
        }
        if (tag.empty()) {
            pos = gt + 1;
            continue;
        }

        size_t colon = tag.find_last_of(':');
        std::string local = (colon == std::string::npos) ? tag : tag.substr(colon + 1);
        if (local.size() >= suffix.size() &&
            local.compare(local.size() - suffix.size(), suffix.size(), suffix) == 0) {
            if (self_closing) {
                pos = gt + 1;
                continue;
            }

            size_t cursor = gt + 1;
            int depth = 1;
            while (cursor < xml.size() && depth > 0) {
                size_t next_lt = xml.find('<', cursor);
                if (next_lt == std::string::npos) {
                    break;
                }
                size_t next_gt = xml.find('>', next_lt);
                if (next_gt == std::string::npos) {
                    break;
                }

                std::string next = xml.substr(next_lt + 1, next_gt - next_lt - 1);
                if (next.empty()) {
                    cursor = next_gt + 1;
                    continue;
                }
                char nfirst = next[0];
                if (nfirst == '?' || nfirst == '!') {
                    cursor = next_gt + 1;
                    continue;
                }
                if (nfirst == '/') {
                    --depth;
                    if (depth == 0) {
                        inner = xml.substr(gt + 1, next_lt - gt - 1);
                        return true;
                    }
                    cursor = next_gt + 1;
                    continue;
                }

                std::string nraw = next;
                size_t nspace = nraw.find_first_of(" \t\r\n");
                if (nspace != std::string::npos) {
                    nraw = nraw.substr(0, nspace);
                }
                if (nraw.empty()) {
                    cursor = next_gt + 1;
                    continue;
                }
                bool nself = false;
                if (nraw.back() == '/') {
                    nself = true;
                }
                if (!nself) {
                    ++depth;
                }
                cursor = next_gt + 1;
            }
            return false;
        }

        pos = gt + 1;
    }
    return false;
}

}  // namespace

std::string ssdp_search(const std::string& search_target, int mx) {
    return "M-SEARCH * HTTP/1.1\r\n"
           "HOST: 239.255.255.250:1900\r\n"
           "MAN: \"ssdp:discover\"\r\n"
           "MX: " + std::to_string(mx) + "\r\n"
           "ST: " + search_target + "\r\n"
           "\r\n";
}

SsdpReply parse_ssdp_reply(const std::string& text) {
    SsdpReply out;

    size_t first_lf = text.find('\n');
    if (first_lf == std::string::npos) {
        return out;
    }

    std::string status_line = text.substr(0, first_lf);
    if (!status_line.empty() && status_line.back() == '\r') {
        status_line.pop_back();
    }

    if (status_line.size() < 12 || status_line.compare(0, 12, "HTTP/1.1 200") != 0) {
        return out;
    }
    if (status_line.size() > 12 && status_line[12] != ' ' && status_line[12] != '\t') {
        return out;
    }

    size_t pos = first_lf + 1;
    while (pos < text.size()) {
        size_t end = text.find('\n', pos);
        if (end == std::string::npos) {
            end = text.size();
        }

        std::string line = text.substr(pos, end - pos);
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        if (line.empty()) {
            pos = end + 1;
            continue;
        }

        size_t colon = line.find(':');
        if (colon != std::string::npos) {
            std::string name = trim(line.substr(0, colon));
            std::string value = trim(line.substr(colon + 1));
            std::string lower = ascii_lower(name);
            if (lower == "location") {
                out.location = value;
            } else if (lower == "st") {
                out.st = value;
            } else if (lower == "usn") {
                out.usn = value;
            } else if (lower == "server") {
                out.server = value;
            }
        }

        pos = end + 1;
    }

    out.ok = !out.location.empty();
    return out;
}

bool parse_url(const std::string& url, Url& out) {
    const std::string scheme = "http://";
    if (url.rfind(scheme, 0) != 0) {
        return false;
    }
    /* A URL comes from the router's description, i.e. from the network. A
     * space or a line break in it would split the request we write with it
     * (2026-12-08). */
    for (unsigned char c : url) {
        if (c <= 0x20 || c == 0x7f) {
            return false;
        }
    }

    size_t pos = scheme.size();
    size_t path_start = url.find_first_of("/?#", pos);
    std::string authority;
    if (path_start == std::string::npos) {
        authority = url.substr(pos);
    } else {
        authority = url.substr(pos, path_start - pos);
    }

    if (authority.empty() || authority.find('@') != std::string::npos) {
        return false;
    }

    std::string host;
    int port = 80;

    if (authority[0] == '[') {
        size_t close_bracket = authority.find(']');
        if (close_bracket == std::string::npos) {
            return false;
        }
        host = authority.substr(1, close_bracket - 1);
        if (host.empty()) {
            return false;
        }
        size_t after = close_bracket + 1;
        if (after < authority.size()) {
            if (authority[after] != ':') {
                return false;
            }
            std::string port_str = authority.substr(after + 1);
            if (port_str.empty()) {
                return false;
            }
            auto [ptr, ec] = std::from_chars(port_str.data(), port_str.data() + port_str.size(), port);
            if (ec != std::errc() || ptr != port_str.data() + port_str.size()) {
                return false;
            }
            if (port < 1 || port > 65535) {
                return false;
            }
        }
    } else {
        size_t colon = authority.find(':');
        if (colon != std::string::npos) {
            if (authority.find(':', colon + 1) != std::string::npos) {
                return false;
            }
            host = authority.substr(0, colon);
            if (host.empty()) {
                return false;
            }
            std::string port_str = authority.substr(colon + 1);
            if (port_str.empty()) {
                return false;
            }
            auto [ptr, ec] = std::from_chars(port_str.data(), port_str.data() + port_str.size(), port);
            if (ec != std::errc() || ptr != port_str.data() + port_str.size()) {
                return false;
            }
            if (port < 1 || port > 65535) {
                return false;
            }
        } else {
            host = authority;
            if (host.empty()) {
                return false;
            }
        }
    }

    std::string path = "/";
    if (path_start != std::string::npos) {
        path = url.substr(path_start);
        if (path.empty()) {
            path = "/";
        }
    }

    out.host = host;
    out.port = port;
    out.path = path;
    return true;
}

Service find_wan_service(const std::string& device_description_xml, const std::string& location) {
    Service result;
    std::string urlbase = extract_element_content(device_description_xml, "URLBase");

    int best_priority = 0;
    size_t pos = 0;
    while (true) {
        pos = find_open_tag(device_description_xml, "service", pos);
        if (pos == std::string::npos) {
            break;
        }

        size_t open_end = device_description_xml.find('>', pos);
        if (open_end == std::string::npos) {
            break;
        }

        size_t close = device_description_xml.find("</service>", open_end);
        if (close == std::string::npos) {
            break;
        }

        std::string service_xml =
            device_description_xml.substr(open_end + 1, close - open_end - 1);
        std::string type = extract_element_content(service_xml, "serviceType");
        std::string control = extract_element_content(service_xml, "controlURL");

        int priority = wan_service_priority(type);
        if (priority > best_priority && !control.empty()) {
            std::string absolute = make_absolute_url(control, urlbase, location);
            if (!absolute.empty()) {
                best_priority = priority;
                result.ok = true;
                result.type = type;
                result.control_url = absolute;
            }
        }

        pos = close + std::string("</service>").size();
    }

    return result;
}

std::string soap_body(const std::string& service_type, const std::string& action,
                      const std::vector<std::pair<std::string, std::string>>& args) {
    std::string out;
    out += "<?xml version=\"1.0\"?>\r\n";
    out += "<s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" ";
    out += "s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\"><s:Body>";
    out += "<u:" + action + " xmlns:u=\"" + service_type + "\">";
    for (const auto& [name, value] : args) {
        out += "<" + name + ">" + xml_escape(value) + "</" + name + ">";
    }
    out += "</u:" + action + "></s:Body></s:Envelope>\r\n";
    return out;
}

std::string soap_request(const std::string& control_url, const std::string& service_type,
                         const std::string& action,
                         const std::vector<std::pair<std::string, std::string>>& args) {
    Url url;
    if (!parse_url(control_url, url)) {
        return "";
    }

    std::string body = soap_body(service_type, action, args);

    std::string hostport;
    if (url.host.find(':') != std::string::npos) {
        hostport = "[" + url.host + "]";
    } else {
        hostport = url.host;
    }
    if (url.port != 80) {
        hostport += ":" + std::to_string(url.port);
    }

    std::string request = "POST " + url.path + " HTTP/1.1\r\n";
    request += "HOST: " + hostport + "\r\n";
    request += "CONTENT-TYPE: text/xml; charset=\"utf-8\"\r\n";
    request += "SOAPACTION: \"" + service_type + "#" + action + "\"\r\n";
    request += "CONTENT-LENGTH: " + std::to_string(body.size()) + "\r\n";
    request += "CONNECTION: close\r\n\r\n";
    request += body;
    return request;
}

std::vector<std::pair<std::string, std::string>> add_port_mapping_args(
    int external_port, const std::string& protocol, int internal_port,
    const std::string& internal_client, const std::string& description, int lease_seconds) {
    return {
        {"NewRemoteHost", ""},
        {"NewExternalPort", std::to_string(external_port)},
        {"NewProtocol", protocol},
        {"NewInternalPort", std::to_string(internal_port)},
        {"NewInternalClient", internal_client},
        {"NewEnabled", "1"},
        {"NewPortMappingDescription", description},
        {"NewLeaseDuration", std::to_string(lease_seconds)},
    };
}

std::vector<std::pair<std::string, std::string>> delete_port_mapping_args(
    int external_port, const std::string& protocol) {
    return {
        {"NewRemoteHost", ""},
        {"NewExternalPort", std::to_string(external_port)},
        {"NewProtocol", protocol},
    };
}

SoapReply parse_soap_reply(const std::string& http_response) {
    SoapReply reply;

    size_t first_lf = http_response.find('\n');
    if (first_lf == std::string::npos) {
        return reply;
    }

    std::string status_line = http_response.substr(0, first_lf);
    if (!status_line.empty() && status_line.back() == '\r') {
        status_line.pop_back();
    }

    // HTTP/1.0 too: some routers' UPnP servers still answer in it
    if (status_line.size() < 9 || status_line.rfind("HTTP/1.", 0) != 0 || status_line[8] != ' ') {
        return reply;
    }

    std::string after = status_line.substr(9);
    size_t space = after.find(' ');
    std::string code_str = (space == std::string::npos) ? after : after.substr(0, space);
    if (code_str.empty()) {
        return reply;
    }

    int status = 0;
    auto [ptr, ec] = std::from_chars(code_str.data(), code_str.data() + code_str.size(), status);
    if (ec != std::errc() || ptr != code_str.data() + code_str.size()) {
        return reply;
    }
    reply.status = status;
    reply.ok = (status == 200);

    size_t pos = first_lf + 1;
    bool chunked = false;
    while (pos < http_response.size()) {
        size_t end = http_response.find('\n', pos);
        if (end == std::string::npos) {
            end = http_response.size();
        }

        std::string line = http_response.substr(pos, end - pos);
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        if (line.empty()) {
            pos = end + 1;
            break;
        }

        size_t colon = line.find(':');
        if (colon != std::string::npos) {
            std::string name = trim(line.substr(0, colon));
            std::string value = trim(line.substr(colon + 1));
            std::string lower_name = ascii_lower(name);
            std::string lower_value = ascii_lower(value);
            if (lower_name == "transfer-encoding" &&
                lower_value.find("chunked") != std::string::npos) {
                chunked = true;
            }
        }

        pos = end + 1;
    }

    /* A last header line with no newline left pos one past the end, and
     * substr threw: any device on the network answering as the router could
     * end the program (security review, 2026-12-08). */
    pos = std::min(pos, http_response.size());
    std::string body;
    if (chunked) {
        body = decode_chunked(http_response.substr(pos));
    } else {
        body = http_response.substr(pos);
    }

    if (reply.ok) {
        std::string response_inner;
        if (find_element_by_local_suffix(body, "Response", response_inner)) {
            parse_leaf_elements(response_inner, reply.values);
        }
    }

    std::map<std::string, std::string> all_values;
    parse_leaf_elements(body, all_values);

    auto code_it = all_values.find("errorCode");
    if (code_it != all_values.end()) {
        int code = 0;
        auto [p2, ec2] =
            std::from_chars(code_it->second.data(), code_it->second.data() + code_it->second.size(), code);
        if (ec2 == std::errc() && p2 == code_it->second.data() + code_it->second.size()) {
            reply.error_code = code;
        }
    }

    auto desc_it = all_values.find("errorDescription");
    if (desc_it != all_values.end()) {
        reply.error_description = desc_it->second;
    }

    return reply;
}

const char* upnp_error_text(int code) {
    switch (code) {
        case 401: return "Invalid Action";
        case 402: return "Invalid Args";
        case 501: return "Action Failed";
        case 606: return "Action not authorized";
        case 714: return "NoSuchEntryInArray";
        case 715: return "WildCardNotPermittedInSrcIP";
        case 716: return "WildCardNotPermittedInExtPort";
        case 718: return "ConflictInMappingEntry";
        case 724: return "SamePortValuesRequired";
        case 725: return "OnlyPermanentLeasesSupported";
        case 726: return "RemoteHostOnlySupportsWildcard";
        case 727: return "ExternalPortOnlySupportsWildcard";
        case 728: return "NoPortMapsAvailable";
        case 729: return "ConflictWithOtherMechanisms";
        default: return "Unknown UPnP error";
    }
}

}  // namespace hormiga::reach::igd
