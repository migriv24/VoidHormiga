/* domain/trash.hpp — deleting is not finishing: the trash (2026-12-04).
 *
 * The author: "deletion and completion are not the same. We should have a
 * 'trash' folder for tasks and stuff too, so we know what got deleted. and the
 * ability to clear the trash permanently."
 *
 * TRASHING IS A REAL DELETE PLUS A RECEIPT. One batch removes the rune and makes
 * a `trashed` rune that says what it was (its title, its kind, its name, when)
 * and carries THE COMMANDS THAT REBUILD IT: `rune new`, every field (setjson, so
 * a value comes back byte for byte), its tags, its links — the same rebuild
 * tasks::convert uses. So the moment something is trashed it is gone from every
 * list, calendar, website and export, and nothing anywhere has to remember to
 * skip trashed things. A `trashed` rune is itself withheld from every public
 * output by kind (kinds::withheld), like a note or a private task.
 *
 *   restore        replay the commands, then remove the receipt
 *   delete forever remove the receipt
 *   empty trash    remove every receipt
 *
 * Its HISTORY (tasks.hpp) is kept on the receipt with a `trashed` line, and
 * restoring writes it back with a `restored` one; a part trashed adds `dropped`
 * to its whole's history.
 *
 * A name taken again since is not overwritten: restore refuses and says so.
 *
 * Pure: a scene in, commands out. Tested in tests/trash_smoke.cpp against a
 * real Void Core (trash, then restore, then compare). */
#pragma once

#include "domain/scene_value.hpp"
#include "domain/tasks.hpp" // the history, the quoting, part_of

#include "voidmaiz/scene.hpp"

#include <set>
#include <string>
#include <vector>

namespace hormiga::trash {

inline constexpr const char* kGlyph = "trashed";

/* What rebuilds `n` exactly: made, every field, every tag, every link it is on.
 * Its history is left out (the receipt carries it, with the trashed line). */
inline std::vector<std::string> rebuild_commands(const maiz::Scene& s, const maiz::SceneNode& n) {
    std::vector<std::string> c = {"rune new " + n.glyph + " " + n.name};
    for (const auto& f : n.fields) {
        if (f.key == tasks::kHistory) continue;
        if (f.value_json.empty() || f.value_json == "\"\"" || f.value_json == "null") continue;
        c.push_back("setjson " + n.name + " " + f.key + " " + tasks::json_cmd_arg(f.value_json));
    }
    std::string tags;
    for (const auto& t : n.tags) tags += " +" + t;
    if (!tags.empty()) c.push_back("tag " + n.name + tags);
    std::set<std::string> seen;
    for (const std::size_t wi : s.wires_at(n.name)) {
        const auto& w = s.wires[wi];
        std::string link = "link " + w.from + " " + w.to;
        if (!w.relation.empty()) link += " --relation " + w.relation;
        if (seen.insert(link).second) c.push_back(link);
    }
    return c;
}

inline std::string joined(const std::vector<std::string>& lines) {
    std::string out;
    for (const auto& l : lines) out += (out.empty() ? "" : "\n") + l;
    return out;
}

/* Into the trash. `receipt` is the trashed rune's (unique) name, `title` what a
 * person knows it by, `now` "YYYY-MM-DD HH:MM". `tell_whole` false when the
 * batch already writes its whole's history (evolving drops parts: one write). */
inline std::vector<std::string> trash_commands(const maiz::Scene& s, const maiz::SceneNode& n, const std::string& receipt,
                                               const std::string& title, const std::string& now,
                                               bool tell_whole = true) {
    std::vector<std::string> c = {"rune new " + std::string(kGlyph) + " " + receipt,
                                  "tag " + receipt + " +type:" + kGlyph,
                                  "set " + receipt + " title " + tasks::quoted(title.empty() ? n.name : title),
                                  "set " + receipt + " was " + tasks::quoted(n.glyph),
                                  "set " + receipt + " rune " + tasks::quoted(n.name),
                                  "set " + receipt + " trashed_at " + tasks::quoted(now),
                                  tasks::set_text(receipt, "restore", joined(rebuild_commands(s, n)))};
    std::string h = field_value(n, tasks::kHistory);
    h += (h.empty() ? "" : "\n") + tasks::history_line(now, "trashed");
    c.push_back(tasks::set_text(receipt, tasks::kHistory, h));
    // a part dropped: its whole remembers
    if (const maiz::SceneNode* whole = tell_whole ? tasks::whole_of(s, n) : nullptr)
        c.push_back(tasks::history_add(*whole, tasks::history_line(now, "dropped", title.empty() ? n.name : title)));
    c.push_back("rm " + n.name);
    return c;
}

/* Out of the trash; empty when its name is taken (`why` says so). */
inline std::vector<std::string> restore_commands(const maiz::Scene& s, const maiz::SceneNode& receipt,
                                                 const std::string& now, std::string* why = nullptr) {
    const std::string name = field_value(receipt, "rune");
    if (name.empty()) {
        if (why) *why = "this receipt does not say what it was";
        return {};
    }
    if (s.find(name)) {
        if (why) *why = "something called " + name + " exists again; rename it first";
        return {};
    }
    std::vector<std::string> c;
    const std::string text = field_value(receipt, "restore");
    std::size_t at = 0;
    while (at < text.size()) {
        std::size_t nl = text.find('\n', at);
        if (nl == std::string::npos) nl = text.size();
        if (nl > at) c.push_back(text.substr(at, nl - at));
        at = nl + 1;
    }
    if (c.empty() || c.front().rfind("rune new ", 0) != 0) {
        if (why) *why = "this receipt cannot rebuild it";
        return {};
    }
    std::string h = field_value(receipt, tasks::kHistory);
    h += (h.empty() ? "" : "\n") + tasks::history_line(now, "restored");
    c.push_back(tasks::set_text(name, tasks::kHistory, h));
    c.push_back("rm " + receipt.name);
    return c;
}

/* The receipts, newest first (trashed_at, then name). */
inline std::vector<const maiz::SceneNode*> receipts(const maiz::Scene& s) {
    std::vector<const maiz::SceneNode*> out;
    for (const auto& n : s.nodes)
        if (n.glyph == kGlyph) out.push_back(&n);
    std::stable_sort(out.begin(), out.end(), [](const maiz::SceneNode* a, const maiz::SceneNode* b) {
        const std::string ta = field_value(*a, "trashed_at"), tb = field_value(*b, "trashed_at");
        return ta != tb ? ta > tb : a->name < b->name;
    });
    return out;
}

} // namespace hormiga::trash
