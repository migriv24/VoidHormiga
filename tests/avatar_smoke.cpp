/* tests/avatar_smoke.cpp — render/avatar.hpp: the drawn ant and station box.
 *
 * What must hold: a look is a pure function of its seed (the same person looks
 * the same on every device and every frame); different people look different;
 * every primitive stays inside the unit square it is drawn in; and a box is
 * never mistaken for an ant (no legs, a Box primitive). */
#include "render/avatar.hpp"

#include <cstdio>
#include <set>

namespace av = hormiga::avatar;

static int failures = 0;
#define CHECK(c)                                                                                                       \
    do {                                                                                                               \
        if (!(c)) {                                                                                                    \
            std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #c);                                          \
            ++failures;                                                                                                \
        }                                                                                                              \
    } while (0)

static bool inside(const std::vector<av::Prim>& ps) {
    for (const auto& p : ps) {
        if (p.kind == av::Prim::Ellipse) {
            if (p.x - p.a < -1.001f || p.x + p.a > 1.001f || p.y - p.b < -1.001f || p.y + p.b > 1.001f) return false;
        } else {
            const float t = p.kind == av::Prim::Segment ? p.w : 0.0f;
            for (float v : {p.x - t, p.x + t, p.a - t, p.a + t, p.y - t, p.y + t, p.b - t, p.b + t})
                if (v < -1.001f || v > 1.001f) return false;
        }
    }
    return true;
}

static std::string key(const av::AntLook& a) {
    char b[256];
    std::snprintf(b, sizeof b, "%.3f %.3f %.3f %.3f %.3f %.3f %d %.3f %.3f %.3f %.3f %.3f %d %.3f", a.head_rx,
                  a.head_ry, a.thorax_rx, a.thorax_ry, a.gaster_rx, a.gaster_ry, a.nodes, a.leg_reach, a.leg_bend,
                  a.antenna_len, a.antenna_curl, a.mandibles, a.stripes, a.tilt);
    return b;
}

int main() {
    // pure: the same seed, the same ant
    const std::string s = av::person_seed("", "Ana", "#d4a017");
    CHECK(key(av::ant_look(s)) == key(av::ant_look(s)));
    CHECK(av::person_seed("00112233445566778899aabbccddeeff", "Ana", "#d4a017") != s); // a pin wins over a name
    // the same name in two colours, and two names in one colour, are different ants
    CHECK(key(av::ant_look(av::person_seed("", "Ana", "#d4a017"))) != key(av::ant_look(av::person_seed("", "Ana", "#2f6fd8"))));
    CHECK(key(av::ant_look(av::person_seed("", "Ana", "#d4a017"))) != key(av::ant_look(av::person_seed("", "Ben", "#d4a017"))));

    // a thousand people: all distinct, all inside their square, both waists and every stripe count seen
    std::set<std::string> looks;
    std::set<int> nodes, stripes;
    int with_mandibles = 0;
    for (int i = 0; i < 1000; ++i) {
        const av::AntLook a = av::ant_look("person-" + std::to_string(i));
        looks.insert(key(a));
        nodes.insert(a.nodes);
        stripes.insert(a.stripes);
        with_mandibles += a.mandibles > 0;
        const auto shape = av::ant_shape(a);
        CHECK(inside(shape));
        CHECK(shape.size() >= 12 + 4); // six legs of two segments, antennae, body
    }
    CHECK(looks.size() == 1000);
    CHECK(nodes.size() == 2 && stripes.size() == 4);
    CHECK(with_mandibles > 200 && with_mandibles < 800);

    // stations: boxes, inside their square, varied, and never an ant
    std::set<std::string> boxes;
    for (int i = 0; i < 200; ++i) {
        const av::BoxLook b = av::box_look("fp-" + std::to_string(i));
        char k[96];
        std::snprintf(k, sizeof k, "%.3f %d %.3f %d %d", b.aspect, b.vents, b.lid, (int)b.antenna, b.light);
        boxes.insert(k);
        const auto shape = av::box_shape(b);
        CHECK(inside(shape));
        bool has_box = false;
        for (const auto& p : shape) has_box = has_box || p.kind == av::Prim::Box;
        CHECK(has_box);
    }
    CHECK(boxes.size() > 150);
    // a station and a person with the same seed do not share bytes (the station's are salted)
    CHECK(av::seed_bytes("x") != av::seed_bytes("station:x"));

    if (failures) {
        std::fprintf(stderr, "avatar_smoke: %d failure(s)\n", failures);
        return 1;
    }
    std::puts("avatar_smoke: ok");
    return 0;
}
