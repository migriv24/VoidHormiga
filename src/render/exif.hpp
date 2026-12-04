/* render/exif.hpp — what a photograph says about itself, and what it must not
 * say on a public page.
 *
 * TWO JOBS, ONE PARSER (2026-11-18, okf/concepts/website/gallery.md):
 *
 *   1. READ the camera's account of a JPEG — when it was taken, on what, at
 *      what exposure — for the gallery's info panel. That is "more information
 *      that can be gathered from them", which is what the author asked a
 *      gallery to be beyond a grid.
 *   2. STRIP the location. Until this day every JPEG on a Hormiga website was
 *      published byte for byte, EXIF included, and a phone writes the GPS
 *      position of every photo it takes. A photo of a member's front porch on
 *      an outreach organization's site was a map pin to that porch. The site
 *      is the render seam, and the seam is where a privacy rule is enforced
 *      (CLAUDE.md rule 6): `strip_gps` runs on every staged JPEG, and `read`
 *      never returns a coordinate — `has_gps` is a boolean so the render can
 *      SAY it removed one, and there is no field that could carry it out.
 *
 * Pure (bytes in, struct or bytes out), so tests/web_smoke.cpp pins it with a
 * hand-built TIFF. A JPEG only: PNG and WebP can carry EXIF too, much more
 * rarely, and that is written down on website/roadmap.md rather than claimed.
 * Header-only and ~200 lines on purpose; no third-party EXIF library, which
 * would be a dependency for a few dozen tag reads (CLAUDE.md rule 5).
 */
#pragma once

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace hormiga::exif {

struct Info {
    bool found = false;      // an EXIF block was there at all
    std::string make, model, lens;
    std::string taken;       // "2026-05-10 14:03" (DateTimeOriginal, reformatted)
    std::string exposure;    // "1/250 s"
    std::string fnumber;     // "f/2.8"
    std::string iso;         // "ISO 400"
    std::string focal;       // "35 mm"
    int orientation = 1;     // 1..8, as the camera wrote it
    bool has_gps = false;    // a GPS block was present (never its values)
};

namespace detail {

struct Tiff {
    const unsigned char* p = nullptr;
    size_t n = 0;
    bool le = true;
    bool ok(size_t off, size_t len) const { return off <= n && len <= n - off; }
    unsigned u16(size_t off) const {
        if (!ok(off, 2)) return 0;
        return le ? (unsigned)(p[off] | p[off + 1] << 8) : (unsigned)(p[off] << 8 | p[off + 1]);
    }
    std::uint32_t u32(size_t off) const {
        if (!ok(off, 4)) return 0;
        return le ? (std::uint32_t)p[off] | (std::uint32_t)p[off + 1] << 8 | (std::uint32_t)p[off + 2] << 16 |
                        (std::uint32_t)p[off + 3] << 24
                  : (std::uint32_t)p[off] << 24 | (std::uint32_t)p[off + 1] << 16 |
                        (std::uint32_t)p[off + 2] << 8 | (std::uint32_t)p[off + 3];
    }
};

inline size_t type_size(unsigned type) {
    switch (type) {
        case 1: case 2: case 6: case 7: return 1;
        case 3: case 8: return 2;
        case 4: case 9: case 11: return 4;
        case 5: case 10: case 12: return 8;
        default: return 0;
    }
}

// where an entry's value lives: inline in the entry, or at an offset
inline size_t value_off(const Tiff& t, size_t entry) {
    const size_t sz = type_size(t.u16(entry + 2)) * t.u32(entry + 4);
    return sz <= 4 ? entry + 8 : (size_t)t.u32(entry + 8);
}

inline std::string ascii(const Tiff& t, size_t entry) {
    const size_t cnt = t.u32(entry + 4), off = value_off(t, entry);
    if (!t.ok(off, cnt)) return {};
    std::string s((const char*)t.p + off, cnt);
    while (!s.empty() && (s.back() == '\0' || s.back() == ' ')) s.pop_back();
    for (char& c : s)
        if ((unsigned char)c < 0x20) c = ' '; // a camera string is not markup or a control code
    return s;
}

inline bool rational(const Tiff& t, size_t entry, double& out, std::uint32_t* num = nullptr,
                     std::uint32_t* den = nullptr) {
    const size_t off = value_off(t, entry);
    const std::uint32_t a = t.u32(off), b = t.u32(off + 4);
    if (!b) return false;
    out = (double)a / b;
    if (num) *num = a;
    if (den) *den = b;
    return true;
}

// find the TIFF block inside a JPEG: the APP1 segment that starts "Exif\0\0"
inline bool find_tiff(const std::vector<unsigned char>& jpg, size_t& start, size_t& len) {
    if (jpg.size() < 4 || jpg[0] != 0xFF || jpg[1] != 0xD8) return false;
    size_t i = 2;
    while (i + 4 <= jpg.size()) {
        if (jpg[i] != 0xFF) return false;
        const unsigned m = jpg[i + 1];
        if (m == 0xDA || m == 0xD9) return false; // the image data: no metadata after this
        const size_t seg = (size_t)jpg[i + 2] << 8 | jpg[i + 3];
        if (seg < 2 || i + 2 + seg > jpg.size()) return false;
        if (m == 0xE1 && seg >= 8 && jpg[i + 4] == 'E' && jpg[i + 5] == 'x' && jpg[i + 6] == 'i' &&
            jpg[i + 7] == 'f') {
            start = i + 10;
            len = seg - 8;
            return true;
        }
        i += 2 + seg;
    }
    return false;
}

} // namespace detail

/* Read the camera's account. Never throws; anything malformed is skipped. */
inline Info read(const std::vector<unsigned char>& jpg) {
    Info out;
    size_t s = 0, n = 0;
    if (!detail::find_tiff(jpg, s, n) || n < 8) return out;
    detail::Tiff t{jpg.data() + s, n, jpg[s] == 'I'};
    if (t.u16(2) != 42) return out;
    out.found = true;
    char buf[64];
    auto walk = [&](size_t ifd, auto&& on) {
        const unsigned cnt = t.u16(ifd);
        for (unsigned k = 0; k < cnt && k < 512; ++k) on(t.u16(ifd + 2 + k * 12), ifd + 2 + k * 12);
    };
    size_t exif_ifd = 0;
    walk(t.u32(4), [&](unsigned tag, size_t e) {
        if (tag == 0x010F) out.make = detail::ascii(t, e);
        else if (tag == 0x0110) out.model = detail::ascii(t, e);
        else if (tag == 0x0112) out.orientation = (int)t.u16(e + 8);
        else if (tag == 0x8769) exif_ifd = t.u32(e + 8);
        else if (tag == 0x8825) out.has_gps = true;
    });
    if (exif_ifd)
        walk(exif_ifd, [&](unsigned tag, size_t e) {
            double v = 0;
            std::uint32_t a = 0, b = 0;
            if (tag == 0x9003) {
                std::string d = detail::ascii(t, e); // "YYYY:MM:DD HH:MM:SS"
                if (d.size() >= 16 && d[4] == ':' && d[7] == ':')
                    out.taken = d.substr(0, 4) + "-" + d.substr(5, 2) + "-" + d.substr(8, 2) + " " + d.substr(11, 5);
            } else if (tag == 0x829A && detail::rational(t, e, v, &a, &b) && v > 0) {
                if (v < 1.0) std::snprintf(buf, sizeof buf, "1/%.0f s", 1.0 / v);
                else std::snprintf(buf, sizeof buf, "%.1f s", v);
                out.exposure = buf;
            } else if (tag == 0x829D && detail::rational(t, e, v) && v > 0) {
                std::snprintf(buf, sizeof buf, "f/%.1f", v);
                out.fnumber = buf;
            } else if (tag == 0x8827) {
                std::snprintf(buf, sizeof buf, "ISO %u", t.u16(e + 8));
                out.iso = buf;
            } else if (tag == 0x920A && detail::rational(t, e, v) && v > 0) {
                std::snprintf(buf, sizeof buf, "%.0f mm", v);
                out.focal = buf;
            } else if (tag == 0xA434) {
                out.lens = detail::ascii(t, e);
            }
        });
    // a model often repeats the make ("Canon" + "Canon EOS R6"): say it once
    if (!out.make.empty() && out.model.rfind(out.make, 0) == 0) out.make.clear();
    return out;
}

/* Remove the location from a JPEG IN PLACE, keeping its size and everything
 * else (orientation, the exposure the gallery prints). Returns true when it
 * changed something.
 *
 * In place, because a staged asset is compared to its source by size and time
 * (render/assets.cpp) and a file that shrank would be re-copied on every
 * render. So the GPS directory's every entry and every value it points at are
 * overwritten with zeros and its count set to 0 — a valid, empty directory —
 * and an XMP packet that mentions a GPS position is blanked to spaces, since
 * a phone can write the position there too. */
inline bool strip_gps(std::vector<unsigned char>& jpg) {
    bool changed = false;
    size_t s = 0, n = 0;
    if (detail::find_tiff(jpg, s, n) && n >= 8) {
        detail::Tiff t{jpg.data() + s, n, jpg[s] == 'I'};
        if (t.u16(2) == 42) {
            const size_t ifd0 = t.u32(4);
            const unsigned cnt = t.u16(ifd0);
            for (unsigned k = 0; k < cnt && k < 512; ++k) {
                const size_t e = ifd0 + 2 + k * 12;
                if (t.u16(e) != 0x8825) continue;
                const size_t gps = t.u32(e + 8);
                const unsigned gc = t.u16(gps);
                for (unsigned g = 0; g < gc && g < 256; ++g) {
                    const size_t ge = gps + 2 + g * 12;
                    if (!t.ok(ge, 12)) break;
                    const size_t sz = detail::type_size(t.u16(ge + 2)) * t.u32(ge + 4);
                    if (sz > 4) {
                        const size_t off = t.u32(ge + 8);
                        if (t.ok(off, sz))
                            for (size_t b = 0; b < sz; ++b) jpg[s + off + b] = 0;
                    }
                    for (size_t b = 0; b < 12; ++b) jpg[s + ge + b] = 0;
                }
                if (t.ok(gps, 2)) { jpg[s + gps] = 0; jpg[s + gps + 1] = 0; }
                changed = changed || gc > 0; // an already-empty directory is not news
            }
        }
    }
    // XMP: APP1 "http://ns.adobe.com/xap/1.0/\0"
    size_t i = 2;
    while (jpg.size() >= 4 && i + 4 <= jpg.size() && jpg[i] == 0xFF) {
        const unsigned m = jpg[i + 1];
        if (m == 0xDA || m == 0xD9) break;
        const size_t seg = (size_t)jpg[i + 2] << 8 | jpg[i + 3];
        if (seg < 2 || i + 2 + seg > jpg.size()) break;
        static const char kXmp[] = "http://ns.adobe.com/xap/1.0/";
        if (m == 0xE1 && seg > sizeof kXmp + 2 &&
            std::string((const char*)&jpg[i + 4], sizeof kXmp - 1) == kXmp) {
            const std::string body((const char*)&jpg[i + 4], seg - 2);
            if (body.find("GPSLatitude") != std::string::npos || body.find("GPSLongitude") != std::string::npos) {
                for (size_t b = i + 4 + sizeof kXmp; b < i + 2 + seg; ++b) jpg[b] = ' ';
                changed = true;
            }
        }
        i += 2 + seg;
    }
    return changed;
}

} // namespace hormiga::exif
