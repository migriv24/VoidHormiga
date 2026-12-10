/* render/icon_codes.hpp — a symbol written INSIDE text: `:heart:` (2026-12-05).
 *
 * The author: *"capabilities to include symbols and icons throughout websites."*
 * An `icon` field puts a symbol beside a heading or a fact; this puts one in
 * the middle of a sentence or a heading, the way people already write emoji
 * shortcodes: `Open daily :clock: 9-5`, `:map-pin: Main Street`.
 *
 * Only a name the vendored Lucide set carries is replaced; anything else is
 * left exactly as written, so a time like `10:30:00`, a ratio, or a colon in
 * prose cannot turn into markup. It runs on ALREADY-ESCAPED html and never
 * inside a tag, so a linkified URL with colons in it is untouched.
 *
 *   web    an inline SVG that inherits the text's colour and size, aria-hidden
 *          (the words around it carry the meaning)
 *   email  the curated list's emoji (render/icon_set.hpp), or nothing: Gmail
 *          strips inline SVG, and an unknown name costs a newsletter a little
 *          decoration, never a stray `:name:` in front of a reader.
 */
#pragma once

#include "lucide_icons.hpp"    // vendored Lucide (ISC; vendor/icons)
#include "render/icon_set.hpp" // the curated names with an emoji each

#include <string>
#include <string_view>

namespace hormiga {

namespace detail {
template <class Fn>
inline std::string icon_codes(const std::string& html, Fn&& replace) {
    if (html.find(':') == std::string::npos) return html;
    std::string out;
    out.reserve(html.size());
    bool in_tag = false;
    size_t i = 0;
    while (i < html.size()) {
        const char c = html[i];
        if (c == '<') in_tag = true;
        if (c == '>') in_tag = false;
        if (!in_tag && c == ':') {
            size_t j = i + 1;
            bool letter = false;
            while (j < html.size() && j - i <= 40 &&
                   ((html[j] >= 'a' && html[j] <= 'z') || (html[j] >= '0' && html[j] <= '9') ||
                    html[j] == '-')) {
                if (html[j] >= 'a' && html[j] <= 'z') letter = true;
                ++j;
            }
            if (letter && j < html.size() && html[j] == ':' && j > i + 1) {
                const std::string_view name(html.data() + i + 1, j - i - 1);
                if (!hormiga::icons::body(name).empty()) {
                    out += replace(name);
                    i = j + 1;
                    continue;
                }
            }
        }
        out += c;
        ++i;
    }
    return out;
}
} // namespace detail

inline std::string icon_codes_web(const std::string& escaped_html) {
    return detail::icon_codes(escaped_html, [](std::string_view name) {
        return hormiga::icons::svg(name, "ico ico-inline");
    });
}

inline std::string icon_codes_email(const std::string& escaped_html) {
    return detail::icon_codes(escaped_html, [](std::string_view name) {
        return std::string(hormiga::iconset::emoji(name));
    });
}

} // namespace hormiga
