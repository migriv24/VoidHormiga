/* domain/look.hpp — a person's look as data (2026-12-20, Q209): five bytes
 * (version, head, shirt, pattern, pattern colour), and the seed bytes looks
 * are grown from. View-free, so the plaza's beacon (domain/plaza_square.hpp),
 * the profile and the CLI can read and write a look; render/avatar.hpp draws
 * it. */
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

namespace hormiga::avatar {

/* Sixteen stable bytes from any string: FNV-1a, then splitmix64 to spread it. */
inline std::array<std::uint8_t, 16> seed_bytes(const std::string& seed) {
    std::uint64_t h = 1469598103934665603ull;
    for (unsigned char ch : seed) h = (h ^ ch) * 1099511628211ull;
    std::array<std::uint8_t, 16> out{};
    for (int k = 0; k < 2; ++k) {
        std::uint64_t z = (h += 0x9e3779b97f4a7c15ull);
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
        z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
        z ^= z >> 31;
        for (int i = 0; i < 8; ++i) out[(std::size_t)(k * 8 + i)] = (std::uint8_t)(z >> (i * 8));
    }
    return out;
}

/* The seed for a person: their pin if known (the same everywhere), else what
 * they show (name and colour), so an avatar exists before a key does. */
/* ── the person figure ──────────────────────────────────────────────────────
 * The author: "very basic right now, just like a semi circle with a circle on
 * top of it (shoulders and head), and then maybe like, a little pattern on the
 * semi circle? (which is like, a shirt) and we can have multiples of those,
 * different colors". It is how a PERSON is told from a station (a box) at a
 * glance. The ant stays the app's emblem.
 *
 * THE LOOK IS DATA, versioned: five bytes (version, head, shirt, pattern,
 * pattern colour), written as 10 hex in the profile and on the plaza's beacon.
 * The same bytes can be drawn differently later (a 3D character, Void Squid)
 * without anyone choosing again. An unknown version or index reads as the
 * default, never as an error: a newer device's look never breaks an older one. */
inline constexpr int kLookVersion = 1;
inline constexpr int kHeadColors = 8, kShirtColors = 12, kPatterns = 8;

struct PersonLook {
    int head = 2;       // 0..kHeadColors-1
    int shirt = 0;      // 0..kShirtColors-1
    int pattern = 0;    // 0..kPatterns-1
    int pattern_color = 11;
};

/* RGB, 0xRRGGBB. Six skin tones and two that are no one's skin, for whoever
 * would rather not say. */
inline unsigned head_rgb(int i) {
    static const unsigned c[kHeadColors] = {0xF6D7C3, 0xEDB98A, 0xD08B5B, 0xAE5D29, 0x7A4A2A, 0x4B2C1A, 0xC9B6E4, 0xA8DCC3};
    return c[(unsigned)i % kHeadColors];
}
inline unsigned shirt_rgb(int i) {
    static const unsigned c[kShirtColors] = {0xD64545, 0xE8833A, 0xE8C547, 0x5BA55B, 0x2E8B8B, 0x3B7DD8,
                                             0x5A4FCF, 0x9B59B6, 0xD9609E, 0x8D6E63, 0x4A4A4A, 0xF2F2F2};
    return c[(unsigned)i % kShirtColors];
}
inline const char* pattern_name(int i) {
    static const char* n[kPatterns] = {"plain", "stripes", "dots", "chevron", "band", "diagonal", "diamond", "split"};
    return n[(unsigned)i % kPatterns];
}
inline int pattern_by_name(const std::string& s) {
    for (int i = 0; i < kPatterns; ++i)
        if (s == pattern_name(i)) return i;
    return -1;
}

inline std::string look_hex(const PersonLook& L) {
    static const char* hx = "0123456789abcdef";
    const int v[5] = {kLookVersion, L.head, L.shirt, L.pattern, L.pattern_color};
    std::string s;
    for (int b : v) s += hx[(b >> 4) & 15], s += hx[b & 15];
    return s;
}
inline bool look_from_bytes(const unsigned char* b, std::size_t n, PersonLook& out) {
    if (n < 5 || b[0] < 1) return false;  // version 0 is nothing; later versions keep these five first
    out.head = b[1] % kHeadColors;
    out.shirt = b[2] % kShirtColors;
    out.pattern = b[3] % kPatterns;
    out.pattern_color = b[4] % kShirtColors;
    return true;
}
inline bool look_from_hex(const std::string& hex, PersonLook& out) {
    if (hex.size() < 10) return false;
    unsigned char b[5];
    for (int i = 0; i < 5; ++i) {
        auto v = [](char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; };
        const int hi = v(hex[2 * i]), lo = v(hex[2 * i + 1]);
        if (hi < 0 || lo < 0) return false;
        b[i] = (unsigned char)(hi * 16 + lo);
    }
    return look_from_bytes(b, 5, out);
}
/* A look nobody chose: grown from the seed (a pin, or a name and colour), so
 * the same person looks the same everywhere until they choose. */
inline PersonLook look_from_seed(const std::string& seed) {
    const auto b = seed_bytes("person:" + seed);
    PersonLook L;
    L.head = b[0] % 6;  // a skin tone; the two others are chosen, never grown
    L.shirt = b[1] % kShirtColors;
    L.pattern = b[2] % kPatterns;
    L.pattern_color = (L.shirt + 1 + b[3] % (kShirtColors - 1)) % kShirtColors;  // never the shirt's own
    return L;
}

}  // namespace hormiga::avatar
