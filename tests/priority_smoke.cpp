/* priority_smoke.cpp — an order as a rune and weighted edges
 * (domain/priority.hpp, 2026-12-18), through the real Void Core.
 *
 * What matters: the first move into an unordered list numbers it, a move
 * between two ordered neighbours writes ONE edge (so two devices moving two
 * tasks never touch each other's edges), `link --weight` updates the edge
 * rather than adding a second, the top and the bottom extend the range (into
 * negative weights), a gap worn too thin is renumbered, and a task with no
 * edge sorts after every task that has one. */
#include "domain/kinds.hpp"
#include "domain/priority.hpp"

#include "voidmaiz/project.hpp"

#include <cstdio>
#include <string>
#include <vector>

static int failures = 0;
#define CHECK(cond)                                                                   \
    do {                                                                              \
        if (!(cond)) {                                                                \
            ++failures;                                                               \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);               \
        }                                                                             \
    } while (0)

namespace pr = hormiga::priority;

static maiz::Scene project(maiz::Core& core) {
    maiz::ProjectOptions po;
    po.mantle = "data";
    return maiz::project_scene(core, po);
}
static bool run(maiz::Core& core, const std::vector<std::string>& cmds) {
    for (const auto& c : cmds) {
        const auto r = core.dispatch(c);
        if (!r.ok) {
            std::printf("  refused: %s\n", c.c_str());
            return false;
        }
    }
    return true;
}
/* The names, as the list shows them after a sort by priority. */
static std::vector<std::string> shown(const maiz::Scene& s, const std::vector<std::string>& names) {
    std::vector<const maiz::SceneNode*> list;
    for (const auto& n : names)
        if (const auto* p = s.find(n)) list.push_back(p);
    pr::sort(s, list);
    std::vector<std::string> out;
    for (const auto* p : list) out.push_back(p->name);
    return out;
}
static int edges_into(const maiz::Scene& s, const std::string& from) {
    int k = 0;
    for (const auto& w : s.wires) k += w.from == from && w.to == pr::kDefault && w.relation == pr::kRelation;
    return k;
}
using V = std::vector<std::string>;

int main() {
    maiz::Core core;
    core.register_glyph(R"({"glyph":"task","label":"Task","kind":"entity","fields":["title","date"]})");
    core.register_glyph(R"({"glyph":"priority","label":"Priority","kind":"measure","fields":["title"]})");
    core.dispatch("mantle new data");
    core.dispatch("use data");
    CHECK(run(core, {"rune new task a", "rune new task b", "rune new task c", "rune new task d"}));

    CHECK(pr::number(1.5) == "1.5" && pr::number(3) == "3" && pr::number(-0.5) == "-0.5");

    // nothing ordered: the list keeps the order it came in, and nothing is made yet
    {
        const maiz::Scene s = project(core);
        CHECK(shown(s, {"a", "b", "c"}) == V({"a", "b", "c"}));
        CHECK(!s.find(pr::kDefault));
        CHECK(pr::move_commands(s, {"a", "b"}, 1, 1).empty()); // not a move
        CHECK(pr::move_commands(s, {"a", "b"}, 0, 5).empty()); // out of range
    }

    // the first move numbers the list, and makes the queue's rune
    {
        const maiz::Scene s = project(core);
        const auto c = pr::move_commands(s, {"a", "b", "c"}, 2, 0); // c to the top
        CHECK(run(core, c));
        const maiz::Scene t = project(core);
        CHECK(t.find(pr::kDefault) && t.find(pr::kDefault)->glyph == pr::kGlyph);
        CHECK(shown(t, {"a", "b", "c"}) == V({"c", "a", "b"}));
        CHECK(pr::weight_of(t, "c") == 3.0 && pr::weight_of(t, "b") == 1.0);
    }

    // between two ordered neighbours: ONE edge written, at the midpoint, and
    // the edge is updated, not doubled
    {
        const maiz::Scene s = project(core);
        const auto c = pr::move_commands(s, {"c", "a", "b"}, 2, 1); // b between c and a
        CHECK(c.size() == 1 && c[0] == "link b priority --relation priority --weight 2.5");
        CHECK(run(core, c));
        const maiz::Scene t = project(core);
        CHECK(shown(t, {"a", "b", "c"}) == V({"c", "b", "a"}));
        CHECK(edges_into(t, "b") == 1);
    }

    // the top and the bottom: one edge each, past the ends, below zero too
    {
        maiz::Scene s = project(core);
        auto c = pr::move_commands(s, {"c", "b", "a"}, 2, 0); // a to the top: 3 + 1
        CHECK(c.size() == 1 && run(core, c) && pr::weight_of(project(core), "a") == 4.0);
        s = project(core);
        c = pr::move_commands(s, {"a", "c", "b"}, 0, 2); // a to the bottom: 2.5 - 1
        CHECK(c.size() == 1 && run(core, c));
        s = project(core);
        CHECK(shown(s, {"a", "b", "c"}) == V({"c", "b", "a"}));
        c = pr::move_commands(s, {"c", "b", "a"}, 0, 2); // c below a (1.5): 0.5
        CHECK(c.size() == 1 && run(core, c));
        s = project(core);
        c = pr::move_commands(s, {"b", "a", "c"}, 0, 2); // b below c: -0.5, a negative weight
        CHECK(c.size() == 1 && c[0].find("--weight -0.5") != std::string::npos && run(core, c));
        CHECK(shown(project(core), {"a", "b", "c"}) == V({"a", "c", "b"}));
    }

    // a task with no edge sorts after every task with one; moving it in among
    // them, between two ordered neighbours, is still one edge
    {
        maiz::Scene s = project(core);
        CHECK(shown(s, {"d", "a", "b", "c"}) == V({"a", "c", "b", "d"}));
        const auto c = pr::move_commands(s, {"a", "c", "b", "d"}, 3, 1); // d between a and c
        CHECK(c.size() == 1 && run(core, c));
        CHECK(shown(project(core), {"a", "b", "c", "d"}) == V({"a", "d", "c", "b"}));
    }

    // a neighbour with no edge: the whole list is renumbered, in its new order
    {
        CHECK(run(core, {"rune new task e"}));
        const maiz::Scene s = project(core);
        const auto c = pr::move_commands(s, {"a", "d", "c", "b", "e"}, 0, 4); // a below e (unordered)
        CHECK(c.size() > 1 && run(core, c));
        const maiz::Scene t = project(core);
        CHECK(shown(t, {"a", "b", "c", "d", "e"}) == V({"d", "c", "b", "e", "a"}));
        CHECK(pr::weight_of(t, "d") == 5.0 && pr::weight_of(t, "a") == 1.0);
    }

    // a gap halved until it wears out: still the right order, every command taken
    {
        bool all = true;
        int renumbered = 0;
        for (int i = 0; i < 80; ++i) {
            const maiz::Scene s = project(core);
            V order = shown(s, {"a", "b", "c", "d", "e"});
            // the last goes in just under the first, again and again: the gap halves
            const auto c = pr::move_commands(s, order, order.size() - 1, 1);
            renumbered += c.size() > 1;
            all &= run(core, c);
            V want = order;
            const std::string last = want.back();
            want.pop_back();
            want.insert(want.begin() + 1, last);
            if (shown(project(core), {"a", "b", "c", "d", "e"}) != want) all = false;
        }
        CHECK(all);
        // each pass halves the same gap: it wears out within about thirty, is
        // renumbered once, and then has room again
        CHECK(renumbered >= 1 && renumbered <= 4);
    }
    {
        // two neighbours a hair apart: the midpoint is not distinct, so renumber
        CHECK(run(core, {"link a priority --relation priority --weight 1",
                         "link b priority --relation priority --weight 1.0000000000001",
                         "link c priority --relation priority --weight 0"}));
        const maiz::Scene s = project(core);
        const V order = shown(s, {"a", "b", "c"});
        CHECK(order == V({"b", "a", "c"}));
        const auto c = pr::move_commands(s, order, 2, 1); // c between b and a
        CHECK(c.size() > 1 && run(core, c));
        CHECK(shown(project(core), {"a", "b", "c"}) == V({"b", "c", "a"}));
    }

    // never public: a priority is a person's own ordering
    {
        const maiz::Scene s = project(core);
        CHECK(hormiga::kinds::withheld(*s.find(pr::kDefault)));
        CHECK(!hormiga::kinds::on_public_map(*s.find(pr::kDefault)));
    }

    if (failures) std::printf("%d failure(s)\n", failures);
    else std::printf("priority_smoke: ok\n");
    return failures ? 1 : 0;
}
