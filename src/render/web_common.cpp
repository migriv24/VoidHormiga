/* render/web_common.cpp — what every website block outside the page shell
 * shares (render/web_blocks.hpp). Small, pure, and pinned by
 * tests/web_smoke.cpp, because each of these was a visible defect first. */
#include "render/web_blocks.hpp"
#include "lucide_icons.hpp" // vendored SVG icon paths (ISC; vendor/icons)

#include <cstdint>

namespace hormiga::web {

std::string Ctx::title_of(const maiz::SceneNode& n) const {
    std::string v = text(n, "title");
    return v.empty() ? humanize(n.name) : v;
}

std::string Ctx::icon(const char* name, const char* cls) const {
    return th.icons ? hormiga::icons::svg(name, cls) : std::string();
}

std::string monogram(const std::string& name, const char* cls) {
    return std::string("<span class=\"") + cls + "\" role=\"img\" aria-label=\"" + html_escape(name) +
           "\" style=\"--mono:" + monogram_color(name) + "\">" + html_escape(initials(name)) + "</span>";
}

} // namespace hormiga::web
