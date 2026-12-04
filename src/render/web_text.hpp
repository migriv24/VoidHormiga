/* render/web_text.hpp — the website's small PURE text helpers: how a link
 * reads, a monogram's initials and colour, which tags are the machine's own.
 * Header-only and free of the application, so tests/web_smoke.cpp pins them
 * without a window (2026-11-18). Declared for the blocks in web_blocks.hpp. */
#pragma once

#include <cctype>
#include <cstdint>
#include <string>

namespace hormiga::web {

inline std::string short_link(const std::string& url, size_t max = 32) {
    std::string s = url;
    for (const char* scheme : {"https://", "http://"})
        if (s.rfind(scheme, 0) == 0) { s = s.substr(std::char_traits<char>::length(scheme)); break; }
    if (s.rfind("www.", 0) == 0) s = s.substr(4);
    // a query string or a fragment is for the machine; the reader wants the place
    if (const size_t q = s.find_first_of("?#"); q != std::string::npos) s.resize(q);
    while (!s.empty() && s.back() == '/') s.pop_back();
    if (s.size() <= max) return s;
    /* Cut at the last path boundary that still fits, so what is left reads as
     * a real (shorter) address rather than a word sliced in half. The host is
     * kept whole even when it alone is over `max`: a truncated domain is a
     * different domain. */
    const size_t slash = s.find('/');
    const std::string host = slash == std::string::npos ? s : s.substr(0, slash);
    if (host.size() + 2 >= max) return host + (slash == std::string::npos ? "" : "/\xe2\x80\xa6");
    size_t cut = s.rfind('/', max - 1);
    if (cut == std::string::npos || cut < host.size()) cut = host.size();
    return s.substr(0, cut) + "/\xe2\x80\xa6"; // "/…"
}

inline std::string initials(const std::string& name) {
    std::string out;
    bool at_word = true;
    for (size_t i = 0; i < name.size() && out.size() < 8;) {
        const unsigned char c = (unsigned char)name[i];
        const size_t len = c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : (c >> 3) == 30 ? 4 : 1;
        const bool sep = c == ' ' || c == '-' || c == '_' || c == '.';
        if (sep) { at_word = true; i += len; continue; }
        if (at_word) {
            std::string cp = name.substr(i, len);
            if (len == 1) cp[0] = (char)std::toupper(c);
            out += cp;
            at_word = false;
            // two initials at most: count code points, not bytes
            size_t cps = 0;
            for (size_t k = 0; k < out.size(); ++k)
                if (((unsigned char)out[k] & 0xC0) != 0x80) ++cps;
            if (cps >= 2) break;
        }
        i += len;
    }
    return out.empty() ? std::string("?") : out;
}

inline std::string monogram_color(const std::string& name) {
    // FNV-1a: stable across machines and builds, which std::hash is not
    std::uint32_t h = 2166136261u;
    for (unsigned char c : name) { h ^= c; h *= 16777619u; }
    // all clear 4.5:1 under white text
    static const char* kPalette[] = {"#8a4b2f", "#2f6f8a", "#6b4fa0", "#2e6b4f", "#a3364a",
                                     "#5a5f1e", "#8a5a12", "#3b4f9c", "#7a3f7a", "#1f6b6b"};
    return kPalette[h % (sizeof kPalette / sizeof kPalette[0])];
}

inline bool is_system_tag(const std::string& t) {
    static const char* kPrefixes[] = {"type:", "clearance:", "lang:", "glyph:", "temper:", "trait:",
                                      "date:", "web-", "farm:", "issue:", "rank:", "color:"};
    for (const char* p : kPrefixes)
        if (t.rfind(p, 0) == 0) return true;
    return t == "located" || t.empty();
}

} // namespace hormiga::web
