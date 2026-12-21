/* plaza_square_smoke.cpp — the open plaza's pure parts (2026-12-20):
 * a pin as twelve words, a moment's code as three, a person's look as five
 * bytes, and the beacon's pages there and back. */
#include "domain/look.hpp"
#include "domain/plaza_square.hpp"
#include "render/avatar.hpp"
#include "sync/pin_words.hpp"

#include <sodium.h>

#include <cstdio>
#include <set>
#include <string>

static int failures = 0;
#define CHECK(c)                                                         \
    do {                                                                 \
        if (!(c)) {                                                      \
            std::printf("  FAIL %s:%d %s\n", __FILE__, __LINE__, #c);    \
            ++failures;                                                  \
        }                                                                \
    } while (0)

namespace pw = hormiga::pinwords;
namespace sq = hormiga::plaza::square;
namespace av = hormiga::avatar;

static void pins() {
    std::printf("pins as words\n");
    CHECK(pw::word_list().size() == 2048);
    /* BIP-0039's own first vector: 128 zero bits are "abandon" eleven times and "about" */
    const auto zero = pw::words_of_pin(std::string(32, '0'));
    CHECK(zero.size() == 12 && zero[0] == "abandon" && zero[10] == "abandon" && zero[11] == "about");
    /* and its "7f7f..." vector */
    const auto v2 = pw::words_of_pin("7f7f7f7f7f7f7f7f7f7f7f7f7f7f7f7f");
    CHECK(v2.size() == 12 && v2[0] == "legal" && v2[1] == "winner" && v2[11] == "yellow");
    const std::string pin = "3a9c0e17b2f4d8615c0a9e3f7b2d4c81";
    const std::string line = pw::pin_as_words(pin);
    std::printf("  %s\n", line.c_str());
    CHECK(pw::pin_from_typed_words(line) == pin);
    /* typed back: any case, dashes, four letters a word */
    std::string typed;
    for (const auto& w : pw::words_of_pin(pin)) typed += (typed.empty() ? "" : "-") + w.substr(0, 4);
    for (char& c : typed) c = (char)std::toupper((unsigned char)c);
    CHECK(pw::pin_from_typed_words(typed) == pin);
    /* the old way still works */
    CHECK(pw::pin_from_typed_words("3a9c 0e17 b2f4 d861 5c0a 9e3f 7b2d 4c81") == pin);
    /* one word wrong is caught by the check (almost always: 1 in 16 slips by) */
    auto w = pw::words_of_pin(pin);
    int caught = 0;
    for (int k = 0; k < 32; ++k) {
        auto x = w;
        x[5] = pw::word_list()[(pw::word_index(w[5]) + 1 + k) % 2048];
        std::string s;
        for (auto& y : x) s += y + " ";
        std::string why;
        if (pw::pin_from_typed_words(s, &why).empty()) ++caught;
    }
    std::printf("  a changed word caught %d of 32 times\n", caught);
    CHECK(caught >= 24);
    std::string why;
    CHECK(pw::pin_from_typed_words("abandon abandon", &why).empty() && why.find("twelve") != std::string::npos);
    CHECK(pw::pin_from_typed_words("zzzz abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon about", &why).empty() &&
          why.find("zzzz") != std::string::npos);
    CHECK(pw::word_index("aban") == 0 && pw::word_index("abandonx") == -1 && pw::word_index("ab") == -1);
    CHECK(pw::words_of_pin("not a pin").empty() && pw::pin_as_words("").empty());
    /* a moment's code */
    const std::string c1 = pw::code_words("K7M2QX"), c2 = pw::code_words("K7M2QY");
    std::printf("  K7M2QX reads %s\n", c1.c_str());
    CHECK(!c1.empty() && c1 != c2 && c1 == pw::code_words("K7M2QX"));
    CHECK(pw::code_words("K7M2Q").empty() && pw::code_words("K7M2Q1").empty());  // 1 is not in the alphabet
    std::set<std::string> distinct;
    const char* abc = "23456789ABCDEFGHJKMNPQRSTUVWXYZ";
    for (int i = 0; i < 31; ++i) distinct.insert(pw::code_words(std::string("22222") + abc[i]));
    CHECK(distinct.size() == 31);
}

static void looks() {
    std::printf("a look\n");
    av::PersonLook L;
    L.head = 4, L.shirt = 7, L.pattern = 3, L.pattern_color = 1;
    const std::string h = av::look_hex(L);
    CHECK(h == "0104070301");
    av::PersonLook back;
    CHECK(av::look_from_hex(h, back) && back.head == 4 && back.shirt == 7 && back.pattern == 3 && back.pattern_color == 1);
    CHECK(!av::look_from_hex("00", back) && !av::look_from_hex("zz04070301", back));
    /* a later version's look keeps its first five bytes readable */
    CHECK(av::look_from_hex("02ff0703010aff", back) && back.head == 0xff % av::kHeadColors);
    const auto s1 = av::look_from_seed("pin-a"), s2 = av::look_from_seed("pin-a");
    CHECK(s1.head == s2.head && s1.shirt == s2.shirt && s1.pattern == s2.pattern);
    CHECK(s1.head < 6 && s1.pattern_color != s1.shirt);
    for (int p = 0; p < av::kPatterns; ++p) {
        L.pattern = p;
        const auto shapes = av::person_shape(L);
        CHECK(shapes.size() >= 2 && shapes.front().slot == 1 && shapes.back().slot == 0);  // shirt first, head last
        for (const auto& s : shapes)
            for (std::size_t i = 0; i + 1 < s.pts.size(); i += 2) CHECK(s.pts[i] >= -1 && s.pts[i] <= 1 && s.pts[i + 1] >= -1 && s.pts[i + 1] <= 1);
        CHECK(av::pattern_by_name(av::pattern_name(p)) == p);
    }
}

static void beacon() {
    std::printf("the beacon\n");
    sq::Beacon me(std::string("\x12\x34\x56\x78", 4));
    sq::Card c;
    c.name = "Ana María de los Ángeles Pérez";  // longer than 24 bytes, accented
    c.kind = sq::Kind::phone;
    c.look.head = 2, c.look.shirt = 5, c.look.pattern = 1, c.look.pattern_color = 9;
    c.tx_1m = -61;
    me.set_card(c);
    me.set_heard({{"aabbccdd", -70}, {"11223344", -55}, {"99887766", -82}});
    const auto pages = me.pages();
    CHECK(pages.size() == 1 + 3 + 2);  // who, three name pages, two of what I hear
    for (const auto& p : pages) CHECK(p.size() == sq::kPageBytes);

    sq::Hearing them;
    them.set_mine("cafef00d");
    for (int round = 0; round < 2; ++round)
        for (const auto& p : pages) CHECK(them.hear("AA:BB", p, -66, 1.0) == "12345678");
    const auto& h = them.heard().at("12345678");
    CHECK(h.complete());
    std::printf("  heard: %s (%s), %zu heard\n", h.card.name.c_str(), sq::kind_name(h.card.kind), h.hears.size());
    CHECK(h.card.name.size() <= sq::kNameMax && h.card.name.rfind("Ana Mar", 0) == 0);
    CHECK(h.card.kind == sq::Kind::phone && h.card.look.shirt == 5 && h.card.look.pattern == 1 && h.card.tx_1m == -61);
    CHECK(h.hears.size() == 3 && h.hears.at("112233") == -55);
    CHECK(them.resolve("112233").empty());  // nobody I know has that id yet
    CHECK(them.resolve("cafef0") == "cafef00d");
    /* only the pages: nothing else in them */
    for (const auto& p : pages) CHECK(p.find("Pérez") == std::string::npos);

    /* garbage, a wrong version, my own echo: ignored */
    CHECK(them.hear("x", "short", -60, 1.0).empty());
    std::string wrong = pages[0];
    wrong[0] = (char)0x20;
    CHECK(them.hear("x", wrong, -60, 1.0).empty());
    sq::Beacon echo(sq::bytes_of_hex("cafef00d"));
    CHECK(them.hear("x", echo.next(), -60, 1.0).empty());

    /* a name with control characters never reaches a screen whole */
    sq::Beacon odd(std::string("\x01\x02\x03\x04", 4));
    sq::Card oc;
    oc.name = std::string("bad\x07name\x1b[2J");
    odd.set_card(oc);
    for (const auto& p : odd.pages()) them.hear("y", p, -60, 2.0);
    CHECK(them.heard().at("01020304").card.name == "badname[2J");

    /* a new name replaces the old one */
    c.name = "Bo";
    me.set_card(c);
    for (const auto& p : me.pages()) them.hear("AA:BB", p, -66, 3.0);
    CHECK(them.heard().at("12345678").card.name == "Bo");

    /* what someone stops saying they hear goes */
    me.set_heard({{"11223344", -55}});
    for (const auto& p : me.pages()) them.hear("AA:BB", p, -66, 4.0);
    CHECK(them.heard().at("12345678").hears.size() == 1);

    them.forget_old(4.0 + sq::kGoneSeconds + 1);
    CHECK(them.heard().empty());
    CHECK(std::string(sq::kind_name(sq::kind_named("station"))) == "station" && sq::kind_named("pc") == sq::Kind::desktop);
}

int main() {
    if (sodium_init() < 0) return 1;
    std::printf("plaza square smoke\n");
    pins();
    looks();
    beacon();
    if (failures) {
        std::printf("%d FAILED\n", failures);
        return 1;
    }
    std::printf("plaza_square_smoke: ok\n");
    return 0;
}
