/* domain/bulk.hpp — the bulk-operation engine (plan §6, §12).
 *
 * THE ENGINE IS A TEMPER-SHAPED PURE PASS. Scene in, commands out, no ImGui,
 * no Void Core, no clock, no I/O. It is the decision procedure that turns a
 * selection plus an intended operation into a partition:
 *
 *     apply  — targets that will change (commands emitted, one per final effect)
 *     noop   — targets that are compatible but already satisfy the operation
 *     skip   — targets refused, each with the FAILED LAW named
 *
 * and a single list of dispatcher commands the caller wraps in ONE
 * `maiz::compile_commit` — one undo frame, replayable, journaled. Nothing here
 * mutates anything; the batch is the transaction.
 *
 * THE LAWS IT ENFORCES (one place, reviewable):
 *   - commutative & idempotent in the selection: target names are deduped, so
 *     compile(op,{a,a}) == compile(op,{a}) and reordering changes nothing;
 *   - pure: no clock, no mutable state; dates are already inside the scene;
 *   - the compatibility partition is per-target, by glyph/tag semantics, never
 *     by human-readable name;
 *   - internal-class fields (notes, email, phone) are never bulk-writable;
 *   - clearance is switch-driven and only for contacts and organizations;
 *   - housekeeping `type:` is never removed by hand and never lies;
 *   - single-valued namespaces (color/icon/shape) are swapped, never doubled;
 *   - bestowed tags are skipped on removal with a redirect, matching the tag
 *     editor (ui/tags.cpp), so a removal the next apply would re-give is
 *     never emitted.
 *
 * This is the host-side tier-1 write (Allomone materialization tier 1, invoked
 * by a person instead of a script), aligned per plan §12.
 */
#pragma once

#include "domain/scene_value.hpp"
#include "domain/tag_kinds.hpp"
#include "domain/kinds.hpp"  // the glyph descriptor: the one schema, read as data
#include "domain/temper.hpp" // the `temper` namespace bestow.hpp calls
#include "gis/geo.hpp"       // parse_geo, which bestow.hpp uses unqualified
namespace hormiga {
using gis::parse_geo;
}
#include "domain/bestow.hpp"
#include "voidmaiz/embed.hpp" // maiz::arg: Void Core's own quoter (SPEC 6.1)
#include "voidmaiz/scene.hpp"

#include <algorithm>
#include <string>
#include <vector>

namespace hormiga::bulk {

enum class Op {
    TagAdd,    // payload = the tag to add
    TagRemove, // payload = the tag to remove
    TagSwap,   // payload = the new value of a single-valued namespace
    FieldSet,  // payload = field key, value = new value
    FieldClear,// payload = field key
    Delete,    // payload unused
    Unplace,   // payload = the geo field to clear ("geo" or "geo_<channel>")
};

struct Skip {
    std::string target;
    std::string reason;
};

struct BulkPlan {
    Op op = Op::TagAdd;
    std::vector<std::string> apply;    // will change; commands emitted for these
    std::vector<std::string> noop;     // compatible but already satisfied
    std::vector<Skip> skip;            // refused, reason named
    std::vector<std::string> commands; // one command per (target, final effect)

    // A compile never "fails"; it partitions. ok() exists so callers get one
    // uniform result shape alongside dispatch_and_reproject's maiz::Result.
    bool ok() const { return true; }
    std::size_t changed() const { return apply.size(); }
};

struct BulkOp {
    Op op = Op::TagAdd;
    std::string payload;              // tag (tag ops) or field key (field ops)
    std::string value;                // FieldSet's new value
    std::vector<std::string> targets; // ordered as selected; duplicates ignored
};

/* ── the small pure predicates the laws are written from ──────────────────── */

/* The single-valued namespaces whose tag means "exactly one value". A second
 * value must retract the first, never coexist (plan §5.2, §12.4). */
inline bool single_valued_ns(std::string_view ns) {
    return ns == "color" || ns == "icon" || ns == "shape";
}

/* Fields a bulk edit may never write. Internal-class fields are the privacy
 * seam (plan §12.5): the engine writes, so its obligation is the strict one —
 * never offer them. The rest are machinery a hand edit only touches through a
 * dedicated tool. */
inline bool refused_field(std::string_view key) {
    if (key == "notes" || key == "email" || key == "phone") return true;
    if (key == "geo" || key == "ref" || key == "ref_off" || key == "ext_uid" ||
        key == "icon_url" || key == "image_url" || key == "canvas" ||
        key == "label_css" || key == "made_by" || key == "ground" ||
        key == "pts" || key == "rings" || key == "bestows" || key == "fields" ||
        key == "hidden")
        return true;
    return key.rfind("geo_", 0) == 0;
}

inline bool declares(const maiz::SceneNode& n, std::string_view key) {
    for (const auto& f : n.fields)
        if (f.key == key) return true;
    return false;
}

/* The Allomone merge law each operation embodies (plan §12.4). The engine never
 * writes a second model of "combining": it names the law in Allomone's own
 * vocabulary, so a reader sees at once that a bulk field set is a `Unique` write
 * and a bulk tag add is the stage-1 set / `All` semantics. */
inline const char* bulk_law(Op op) {
    switch (op) {
    case Op::FieldSet:
    case Op::FieldClear:
    case Op::TagSwap: return "Unique"; // one authored answer per target
    case Op::TagAdd: return "All";     // stage-1 set: idempotent, commutative
    default: return "";                // delete/remove/unplace: no combining
    }
}

/* The field's editor class, from the one schema (built-in descriptor first,
 * then the database-defined kind's own fields). "" when unknown — which is the
 * headless case, and the key-level rules in `refused_field` still hold. */
inline std::string editor_of(const kinds::Registry& reg, const std::string& glyph,
                             const std::string& key) {
    for (const auto& f : kinds::builtin_fields(glyph))
        if (f.key == key) return f.editor;
    const kinds::Kind* k = reg.find(glyph);
    if (k)
        for (const auto& f : k->fields)
            if (f.key == key) return f.editor;
    return {};
}

/* Editor classes a bulk field edit never drives: they need a file, a
 * content-addressed asset, or a giver's authority, not a shared value. */
inline bool editor_refused_for_bulk(std::string_view ed) {
    return ed == "image" || ed == "path" || ed == "bestow" || ed == "hidden";
}

/* The rune of the giver that covers `rune` and gives it `tag`, or "" when none
 * does. Bestowed tags are the one owned tag that behaves derived: removing one
 * here would be re-given by the next apply, so removal is skipped with a
 * redirect (plan §12.8). Returns a NAME, not a pointer, because
 * `bestow::covering` builds its answer each call. */
inline std::string covering_giver_name(const maiz::Scene& data,
                                       const maiz::SceneNode& rune,
                                       std::string_view tag) {
    for (const auto& g : bestow::covering(data, rune))
        if (g.tag == tag) return g.rune;
    return {};
}

/* ── the per-target decision ──────────────────────────────────────────────── */

/* Returns the commands for ONE target and sets `reason` when the target is
 * refused. An empty command list with an empty reason means "compatible, but
 * nothing to do" (a noop). */
inline std::vector<std::string> compile_one(Op op, const maiz::Scene& data,
                                            const maiz::SceneNode& n,
                                            const std::string& payload,
                                            const std::string& value,
                                            const kinds::Registry& reg,
                                            std::string& reason) {
    using tagkind::Kind;
    using tagkind::ns_of;
    using tagkind::value_of;

    if (op == Op::Delete) return {"rm " + n.name};

    if (op == Op::Unplace) {
        const std::string field = payload.empty() ? "geo" : payload;
        if (!declares(n, field)) {
            reason = "the glyph '" + n.glyph + "' has no field '" + field + "' (not a located kind)";
            return {};
        }
        const bool geo_empty = field_value(n, field.c_str()).empty();
        const bool needs_located = field == "geo" && has_tag(n, "located");
        if (geo_empty && !needs_located) return {};
        std::vector<std::string> out = {"set " + n.name + " " + field + " \"\""};
        if (needs_located) out.push_back("tag " + n.name + " -located");
        return out;
    }

    if (op == Op::FieldSet || op == Op::FieldClear) {
        const std::string key = payload;
        if (refused_field(key)) {
            reason = "the field '" + key + "' is not bulk-editable";
            return {};
        }
        if (!declares(n, key)) {
            reason = "the glyph '" + n.glyph + "' has no field '" + key + "'";
            return {};
        }
        if (editor_refused_for_bulk(editor_of(reg, n.glyph, key))) {
            reason = "the field '" + key + "' has an editor that is not bulk-editable";
            return {};
        }
        const std::string cur = field_value(n, key.c_str());
        if (op == Op::FieldSet) {
            if (cur == value) return {};
            return {"set " + n.name + " " + key + " " + maiz::arg(value)};
        }
        if (cur.empty()) return {};
        return {"set " + n.name + " " + key + " \"\""};
    }

    // tag operations
    const std::string tag = payload;
    const Kind k = tagkind::classify(tag);

    if (op == Op::TagRemove) {
        if (k == Kind::Housekeeping) {
            reason = "'" + tag + "' is this rune's kind, restated as a tag; it is not removed by hand";
            return {};
        }
        if (const std::string giver = covering_giver_name(data, n, tag); !giver.empty()) {
            reason = "'" + tag + "' is given by '" + giver + "'; remove it at its source";
            return {};
        }
        if (!has_tag(n, tag.c_str())) return {};
        return {"tag " + n.name + " -" + tag};
    }

    // TagAdd and TagSwap share the add path; TagSwap is the explicit spelling.
    if (k == Kind::Clearance) {
        if (n.glyph != "contact" && n.glyph != "organization") {
            reason = "clearance is only for contacts and organizations";
            return {};
        }
    } else if (k == Kind::Housekeeping) {
        // `type:<glyph>` must restate the rune's own kind; anything else lies.
        if (value_of(tag) != n.glyph) {
            reason = "'" + tag + "' would restate the wrong kind (" + n.glyph + ")";
            return {};
        }
    }

    const std::string ns(ns_of(tag));
    if (!ns.empty() && single_valued_ns(ns)) {
        // exactly one value per namespace: retract the current, then add the new
        const std::string cur = tag_value(n, ns.c_str());
        if (cur == value_of(tag)) return {};
        std::string cmd = "tag " + n.name;
        if (!cur.empty()) cmd += " -" + ns + ":" + cur;
        cmd += " +" + tag;
        return {cmd};
    }

    if (has_tag(n, tag.c_str())) return {};
    return {"tag " + n.name + " +" + tag};
}

/* ── the engine ──────────────────────────────────────────────────────────── */

inline BulkPlan compile(const BulkOp& op, const maiz::Scene& data,
                        const kinds::Registry& reg) {
    BulkPlan plan;
    plan.op = op.op;

    // Deduplicate the selection, preserving first occurrence: this is the
    // commutative/idempotent law at the selection level (plan §12.3).
    std::vector<std::string> targets;
    for (const auto& t : op.targets)
        if (std::find(targets.begin(), targets.end(), t) == targets.end())
            targets.push_back(t);

    for (const auto& name : targets) {
        const maiz::SceneNode* n = nullptr;
        for (const auto& node : data.nodes)
            if (node.name == name) { n = &node; break; }
        if (!n) {
            plan.skip.push_back({name, "no longer in the database"});
            continue;
        }
        std::string reason;
        std::vector<std::string> cmds =
            compile_one(op.op, data, *n, op.payload, op.value, reg, reason);
        if (!reason.empty()) {
            plan.skip.push_back({name, reason});
        } else if (cmds.empty()) {
            plan.noop.push_back(name);
        } else {
            plan.apply.push_back(name);
            for (auto& c : cmds) plan.commands.push_back(std::move(c));
        }
    }
    return plan;
}

/* The convenience form: the process registry. The registry supplies editor
 * classes; with none remembered (headless), the key-level laws still hold. */
inline BulkPlan compile(const BulkOp& op, const maiz::Scene& data) {
    return compile(op, data, kinds::current());
}

} // namespace hormiga::bulk
