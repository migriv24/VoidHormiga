/* web_smoke.cpp — the website's small pure pieces, pinned (2026-11-18).
 *
 * Each of these was a visible defect or a privacy hole first:
 *
 *   short_link     a 70-character URL was the widest thing on a directory card
 *   initials       a person with no photo left a hole where the face goes
 *   is_free        "is this free?" was a sentence nobody could filter on
 *   faq / marquee  one parser, so the website and the newsletter agree
 *   exif           every JPEG on a Hormiga site carried its GPS position
 *
 * Links no renderer and no view.
 */
#include "../src/render/event_facts.hpp"
#include "../src/render/exif.hpp"

#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

#include "../src/render/web_text.hpp"

static int fails = 0;
static void check(bool ok, const std::string& what) {
    std::cout << (ok ? "  ok   " : "  FAIL ") << what << "\n";
    if (!ok) ++fails;
}

// a minimal JPEG: SOI, an APP1 Exif segment holding a little-endian TIFF, EOI.
// The TIFF's layout, every offset from its first byte:
//     0  header                       76  Exif IFD (2 entries)
//     8  IFD0 (4 entries)            106  DateTimeOriginal, 20 bytes
//    62  Make "Canon\0"              126  FNumber, one rational (28/10)
//    68  Model "EOS Cat\0"           134  GPS IFD (1 entry)
//                                    152  GPSLatitude, three rationals (44/1 3/1 15/1)
static std::vector<unsigned char> fake_jpeg() {
    std::vector<unsigned char> t;
    auto u16 = [&](unsigned v) { t.push_back(v & 0xFF); t.push_back((v >> 8) & 0xFF); };
    auto u32 = [&](std::uint32_t v) { for (int i = 0; i < 4; ++i) t.push_back((v >> (8 * i)) & 0xFF); };
    auto entry = [&](unsigned tag, unsigned type, std::uint32_t count, std::uint32_t value) {
        u16(tag); u16(type); u32(count); u32(value);
    };
    auto bytes = [&](const char* p, size_t n) { for (size_t i = 0; i < n; ++i) t.push_back((unsigned char)p[i]); };
    t = {'I', 'I'}; u16(42); u32(8);
    u16(4);
    entry(0x010F, 2, 6, 62); entry(0x0110, 2, 8, 68); entry(0x8769, 4, 1, 76); entry(0x8825, 4, 1, 134);
    u32(0);
    bytes("Canon\0", 6);
    bytes("EOS Cat\0", 8);
    u16(2); entry(0x9003, 2, 20, 106); entry(0x829D, 5, 1, 126); u32(0);
    bytes("2026:05:10 14:03:22\0", 20);
    u32(28); u32(10);
    u16(1); entry(0x0002, 5, 3, 152); u32(0);
    for (std::uint32_t v : {44u, 1u, 3u, 1u, 15u, 1u}) u32(v);
    std::vector<unsigned char> j = {0xFF, 0xD8, 0xFF, 0xE1};
    const size_t seg = 2 + 6 + t.size();
    j.push_back((unsigned char)((seg >> 8) & 0xFF));
    j.push_back((unsigned char)(seg & 0xFF));
    for (char ch : std::string("Exif\0\0", 6)) j.push_back((unsigned char)ch);
    j.insert(j.end(), t.begin(), t.end());
    j.push_back(0xFF); j.push_back(0xD9);
    return j;
}

int main() {
    using hormiga::web::short_link;
    std::cout << "short_link\n";
    check(short_link("https://www.example.org/", 32) == "example.org", "scheme, www and a trailing slash go");
    check(short_link("http://example.org/a?utm=1#x", 32) == "example.org/a", "a query and a fragment go");
    const std::string s = short_link("https://www.example.org/programs/housing/working-group/2026/notes/", 32);
    check(s.size() <= 36 && s.rfind("example.org/", 0) == 0 && s.find("\xe2\x80\xa6") != std::string::npos,
          "a long path is cut at a slash with an ellipsis: " + s);
    check(short_link("https://a-very-long-domain-name-for-a-small-group.example.org/x", 20)
                  .rfind("a-very-long-domain-name-for-a-small-group.example.org", 0) == 0,
          "the host is never cut (a truncated domain is a different domain)");

    std::cout << "initials\n";
    check(hormiga::web::initials("Ana Ruiz") == "AR", "two words, two letters");
    check(hormiga::web::initials("garfield") == "G", "one word, one letter, upper-cased");
    check(hormiga::web::initials("\xc3\x89lia N\xc3\xba\xc3\xb1" "ez") == "\xc3\x89N", "an accent survives (the first code point)");
    check(hormiga::web::initials("Mar\xc3\xad" "a Jos\xc3\xa9 Pe\xc3\xb1" "a") == "MJ", "at most two");
    check(hormiga::web::initials("") == "?", "an empty name is a question mark, not nothing");

    std::cout << "event facts\n";
    using hormiga::events::is_free;
    check(is_free("Free") && is_free("free!") && is_free(" Gratis ") && is_free("$0") && is_free("No cost"),
          "free, in the ways people write it");
    check(!is_free("") && !is_free("$5") && !is_free("Sliding scale"), "blank is not free; a price is not free");
    check(!is_free("Free parking, $10 entry"), "a sentence that starts with Free is not a free event");
    check(!is_free("$5 suggested"), "a suggested donation is not free");
    check(hormiga::events::cost_label("gratis", "en") == "Free" && hormiga::events::cost_label("free", "es") == "Gratis",
          "a free event reads in the page's language");
    check(hormiga::events::ages_label("0-4", "en") == "Ages 0-4" && hormiga::events::ages_label("Teens", "en") == "Teens",
          "a bare range gets a word; words are left alone");

    std::cout << "exif\n";
    std::vector<unsigned char> j = fake_jpeg();
    const auto info = hormiga::exif::read(j);
    check(info.found, "the EXIF block is found");
    check(info.make == "Canon" && info.model == "EOS Cat", "make and model: " + info.make + " / " + info.model);
    check(info.taken == "2026-05-10 14:03", "the date taken, readable: " + info.taken);
    check(info.fnumber == "f/2.8", "the aperture: " + info.fnumber);
    check(info.has_gps, "a GPS block is noticed (and its values are never returned)");
    const size_t before = j.size();
    check(hormiga::exif::strip_gps(j), "strip_gps reports a change");
    check(j.size() == before, "...in place, at the same size (staging compares sizes)");
    const auto after = hormiga::exif::read(j);
    check(after.make == "Canon" && after.taken == "2026-05-10 14:03", "...keeping everything else");
    bool lat_left = false;
    for (size_t i = 0; i + 8 <= j.size(); ++i)
        if (j[i] == 44 && j[i + 1] == 0 && j[i + 2] == 0 && j[i + 3] == 0 && j[i + 4] == 1 && j[i + 5] == 0)
            lat_left = true;
    check(!lat_left, "...and the latitude's bytes are gone");
    check(!hormiga::exif::strip_gps(j), "stripping twice changes nothing");
    std::vector<unsigned char> png = {0x89, 'P', 'N', 'G'};
    check(!hormiga::exif::read(png).found && !hormiga::exif::strip_gps(png), "not a JPEG: left alone");

    std::cout << (fails ? "web_smoke: FAILED\n" : "web_smoke: all ok\n");
    return fails ? 1 : 0;
}
