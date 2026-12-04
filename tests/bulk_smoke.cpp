/* bulk_smoke.cpp — the bulk-operation engine, checked headless (plan §6, §12).
 *
 * The engine is a pure pass: Scene in, commands out. This file builds a scene
 * by hand rather than through the dispatcher, so what is pinned here is the
 * decision procedure, not Void Core. The cases cover the four laws the plan
 * demands of compile(): commutativity and idempotence in the selection, purity,
 * and the compatibility partition with the failed law named per refusal.
 *
 * Links no window and no renderer. `voidmaiz` is linked for maiz::arg.
 */
#include "../src/domain/bulk.hpp"

#include <algorithm>
#include <iostream>
#include <string>

static int failures = 0;
#define CHECK(cond)                                                                \
    do {                                                                           \
        if (!(cond)) {                                                             \
            ++failures;                                                            \
            std::cerr << "FAIL " << __FILE__ << ":" << __LINE__ << "  " #cond "\n"; \
        }                                                                          \
    } while (0)

static maiz::SceneNode node(const std::string& name, const std::string& glyph) {
    maiz::SceneNode n;
    n.name = name;
    n.glyph = glyph;
    return n;
}
static void field(maiz::SceneNode& n, const std::string& k, const std::string& v) {
    maiz::SceneField f;
    f.key = k;
    f.value_json = "\"" + v + "\"";
    f.is_string = true;
    n.fields.push_back(f);
}
static void tag(maiz::SceneNode& n, const std::string& t) { n.tags.push_back(t); }

static bool has_cmd(const std::vector<std::string>& cmds, const std::string& want) {
    return std::find(cmds.begin(), cmds.end(), want) != cmds.end();
}
static std::vector<std::string> sorted(std::vector<std::string> v) {
    std::sort(v.begin(), v.end());
    return v;
}

int main() {
    using namespace hormiga;
    using hormiga::bulk::Op;

    // ── a scene: two contacts, one event, one shape giver, one stale name ──
    maiz::Scene s;
    s.mantle = "data";
    s.nodes.push_back(node("ana", "contact"));
    field(s.nodes.back(), "role", "Volunteer");
    field(s.nodes.back(), "notes", "shy");
    tag(s.nodes.back(), "volunteer");
    s.nodes.push_back(node("bea", "contact"));
    field(s.nodes.back(), "role", "Coordinator");
    tag(s.nodes.back(), "color:red");
    s.nodes.push_back(node("fair", "event"));
    field(s.nodes.back(), "date", "2026-08-19");
    tag(s.nodes.back(), "type:event");
    s.nodes.push_back(node("shape-1", "mapshape"));
    field(s.nodes.back(), "bestows", "apple");
    field(s.nodes.back(), "geo1", "-1,-1");
    field(s.nodes.back(), "geo2", "1,1");
    field(s.nodes.back(), "kind", "rect");
    // ana sits inside the shape and carries the bestowed tag
    field(s.nodes[0], "geo", "0,0");
    tag(s.nodes[0], "apple");

    // ── 1. tag add across kinds: the operation that is kind-blind ──────────
    {
        bulk::BulkOp op{Op::TagAdd, "kw:food", "", {"ana", "fair"}};
        const auto p = bulk::compile(op, s);
        CHECK(p.skip.empty());
        CHECK(p.apply.size() == 2);
        CHECK(has_cmd(p.commands, "tag ana +kw:food"));
        CHECK(has_cmd(p.commands, "tag fair +kw:food"));
    }
    // already-tagged is a noop, not a re-add
    {
        bulk::BulkOp op{Op::TagAdd, "volunteer", "", {"ana"}};
        const auto p = bulk::compile(op, s);
        CHECK(p.apply.empty());
        CHECK(p.noop.size() == 1 && p.noop[0] == "ana");
        CHECK(p.commands.empty());
    }
    // duplicate selection is deduped: compile(op,{a,a}) == compile(op,{a})
    {
        bulk::BulkOp op{Op::TagAdd, "kw:food", "", {"ana", "ana"}};
        const auto p = bulk::compile(op, s);
        CHECK(p.apply.size() == 1);
        CHECK(p.commands.size() == 1);
    }
    // commutative in the selection: same command set either order
    {
        bulk::BulkOp a{Op::TagAdd, "kw:food", "", {"ana", "fair"}};
        bulk::BulkOp b{Op::TagAdd, "kw:food", "", {"fair", "ana"}};
        CHECK(sorted(bulk::compile(a, s).commands) ==
              sorted(bulk::compile(b, s).commands));
    }
    // stale target is skipped, not aborted
    {
        bulk::BulkOp op{Op::Delete, "", "", {"gone"}};
        const auto p = bulk::compile(op, s);
        CHECK(p.apply.empty());
        CHECK(p.skip.size() == 1 && p.skip[0].reason == "no longer in the database");
    }

    // ── 2. clearance: only contacts and organizations ──────────────────────
    {
        bulk::BulkOp op{Op::TagAdd, "clearance:public", "", {"ana", "fair"}};
        const auto p = bulk::compile(op, s);
        CHECK(p.apply.size() == 1 && p.apply[0] == "ana");
        CHECK(p.skip.size() == 1 && p.skip[0].target == "fair");
        CHECK(has_cmd(p.commands, "tag ana +clearance:public"));
    }

    // ── 3. housekeeping `type:` never lies and is never removed by hand ────
    {
        bulk::BulkOp op{Op::TagAdd, "type:event", "", {"ana", "fair"}};
        const auto p = bulk::compile(op, s);
        CHECK(p.skip.size() == 1 && p.skip[0].target == "ana"); // type:event on a contact lies
        CHECK(p.noop.size() == 1 && p.noop[0] == "fair");       // already has type:event
        CHECK(p.commands.empty());
    }
    {
        bulk::BulkOp op{Op::TagRemove, "type:event", "", {"fair"}};
        const auto p = bulk::compile(op, s);
        CHECK(p.apply.empty() && p.commands.empty());
        CHECK(p.skip.size() == 1 && p.skip[0].target == "fair"); // housekeeping is protected
    }

    // ── 4. single-valued namespaces swap, never double ─────────────────────
    {
        bulk::BulkOp op{Op::TagAdd, "color:blue", "", {"bea"}};
        const auto p = bulk::compile(op, s);
        CHECK(p.apply.size() == 1);
        CHECK(has_cmd(p.commands, "tag bea -color:red +color:blue"));
    }
    {
        bulk::BulkOp op{Op::TagSwap, "color:red", "", {"bea"}}; // already red
        const auto p = bulk::compile(op, s);
        CHECK(p.apply.empty());
        CHECK(p.noop.size() == 1 && p.noop[0] == "bea");
    }

    // ── 5. field set: shared key applies; divergent key is skipped ─────────
    {
        bulk::BulkOp op{Op::FieldSet, "role", "Leader", {"ana", "bea", "fair"}};
        const auto p = bulk::compile(op, s);
        CHECK(p.apply.size() == 2); // ana, bea both declare `role`
        CHECK(p.skip.size() == 1 && p.skip[0].target == "fair"); // event has no role
        CHECK(has_cmd(p.commands, "set ana role 'Leader'"));
        CHECK(has_cmd(p.commands, "set bea role 'Leader'"));
    }
    // field set to its current value is a noop
    {
        bulk::BulkOp op{Op::FieldSet, "role", "Volunteer", {"ana"}};
        const auto p = bulk::compile(op, s);
        CHECK(p.apply.empty() && p.noop.size() == 1);
    }
    // the internal-class privacy seam: notes is never bulk-writable
    {
        bulk::BulkOp op{Op::FieldSet, "notes", "x", {"ana"}};
        const auto p = bulk::compile(op, s);
        CHECK(p.apply.empty() && p.commands.empty());
        CHECK(p.skip.size() == 1 && p.skip[0].target == "ana");
    }
    // field clear
    {
        bulk::BulkOp op{Op::FieldClear, "role", "", {"ana", "bea"}};
        const auto p = bulk::compile(op, s);
        CHECK(p.apply.size() == 2);
        CHECK(has_cmd(p.commands, "set ana role \"\""));
        CHECK(has_cmd(p.commands, "set bea role \"\""));
    }

    // ── 6. delete ──────────────────────────────────────────────────────────
    {
        bulk::BulkOp op{Op::Delete, "", "", {"ana", "bea"}};
        const auto p = bulk::compile(op, s);
        CHECK(p.apply.size() == 2);
        CHECK(has_cmd(p.commands, "rm ana"));
        CHECK(has_cmd(p.commands, "rm bea"));
    }

    // ── 7. unplace: geo clear, -located only on the base channel ───────────
    {
        // ana has geo "0,0" and (below) the located tag
        maiz::Scene s2 = s;
        s2.nodes[0].tags.push_back("located");
        bulk::BulkOp op{Op::Unplace, "geo", "", {"ana", "bea"}};
        const auto p = bulk::compile(op, s2);
        CHECK(p.apply.size() == 1 && p.apply[0] == "ana");
        CHECK(has_cmd(p.commands, "set ana geo \"\""));
        CHECK(has_cmd(p.commands, "tag ana -located"));
        CHECK(p.skip.size() == 1 && p.skip[0].target == "bea"); // contact without geo
    }

    // ── 8. bestowed tags are skipped on removal, with a redirect ───────────
    {
        bulk::BulkOp op{Op::TagRemove, "apple", "", {"ana"}};
        const auto p = bulk::compile(op, s);
        CHECK(p.apply.empty() && p.commands.empty());
        CHECK(p.skip.size() == 1 && p.skip[0].target == "ana");
        CHECK(p.skip[0].reason.find("shape-1") != std::string::npos); // points at the giver
    }
    // ...but removing a tag nobody gives is a plain removal
    {
        bulk::BulkOp op{Op::TagRemove, "volunteer", "", {"ana"}};
        const auto p = bulk::compile(op, s);
        CHECK(p.apply.size() == 1);
        CHECK(has_cmd(p.commands, "tag ana -volunteer"));
    }

    // ── 9. the Allomone merge law each op embodies, and the editor-class
    // refinement that reads the ONE schema as data (plan §11.7, §12.4) ───────
    CHECK(std::string(bulk::bulk_law(bulk::Op::FieldSet)) == "Unique");
    CHECK(std::string(bulk::bulk_law(bulk::Op::TagSwap)) == "Unique");
    CHECK(std::string(bulk::bulk_law(bulk::Op::TagAdd)) == "All");
    {
        // a field with an image editor is not bulk-editable: the registry is the
        // one schema, read as data, so the refusal is type-level rather than a
        // hand-maintained list.
        kinds::remember_builtin(
            R"({"glyph":"contact","fields":["avatar"],)"
            R"("hints":{"editors":{"avatar":"image"},"labels":{"avatar":"Photo"}}})");
        maiz::Scene s2 = s;
        field(s2.nodes[0], "avatar", "cat.jpg"); // ana declares it now
        bulk::BulkOp op{Op::FieldSet, "avatar", "cat2.jpg", {"ana"}};
        const auto p = bulk::compile(op, s2);
        CHECK(p.apply.empty() && p.commands.empty());
        CHECK(p.skip.size() == 1 && p.skip[0].target == "ana");
        CHECK(p.skip[0].reason.find("not bulk-editable") != std::string::npos);
    }

    if (failures == 0) std::cout << "bulk smoke: ok\n";
    else std::cerr << "bulk smoke: " << failures << " failure(s)\n";
    return failures == 0 ? 0 : 1;
}
