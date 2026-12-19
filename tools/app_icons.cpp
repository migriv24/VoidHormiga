/* tools/app_icons.cpp — writes each application's launcher icon as PNGs
 * (2026-12-03). The icons are geometry (render/app_icon.hpp); this draws them
 * at Android's five densities into android/res/<flavor>/mipmap-<dpi>/
 * ic_launcher.png, which build_apk.ps1 compiles into each APK. Re-run after
 * changing the shapes or colours, and commit what it writes:
 *
 *   app_icons <repo>/android/res
 */
#include "render/app_icon.hpp"

#include "stb_image_write.h"

#include <cstdio>
#include <filesystem>
#include <string>

int main(int argc, char** argv) {
    if (argc != 2) {
        std::fprintf(stderr, "usage: app_icons <android/res>\n");
        return 2;
    }
    const std::filesystem::path root = argv[1];
    const struct {
        const char* dpi;
        int px;
    } kDensities[] = {{"mdpi", 48}, {"hdpi", 72}, {"xhdpi", 96}, {"xxhdpi", 144}, {"xxxhdpi", 192}};
    int wrote = 0;
    for (const char* key : {"full", "calendar", "maps", "notes", "plaza", "pagina"})
        for (const auto& d : kDensities) {
            const auto dir = root / key / (std::string("mipmap-") + d.dpi);
            std::filesystem::create_directories(dir);
            const auto px = hormiga::app_icon::render(key, d.px);
            const std::string out = (dir / "ic_launcher.png").string();
            if (!stbi_write_png(out.c_str(), d.px, d.px, 4, px.data(), d.px * 4)) {
                std::fprintf(stderr, "could not write %s\n", out.c_str());
                return 1;
            }
            ++wrote;
        }
    std::printf("%d icons written under %s\n", wrote, root.string().c_str());
    return 0;
}
