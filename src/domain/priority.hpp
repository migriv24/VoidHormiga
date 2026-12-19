/* domain/priority.hpp — an ORDER as runes and weighted edges (2026-12-18).
 *
 * The author: "instead of just storing an integer, we are actually connecting
 * the task rune to a rune concept of priority, and the weight of that priority
 * (the weighted edge) is the actual priority ... even when creating linear
 * concepts like queues, priorities, and time based tasks, we always maintain
 * our rune/mantle/holiday structure."
 *
 * So a priority is a RUNE (glyph `priority`, Void Core kind `measure`), and a
 * task's place in it is an EDGE to it whose weight is the value:
 *
 *     call-the-venue --[priority, weight 3]--> priority
 *     water-plants   --[priority, weight 1.5]--> priority
 *
 * Void Core SPEC §3.7.1: an edge to a `measure` rune is an attribute
 * assertion, its weight the attribute's value. Higher is more important and is
 * listed first; a task with no edge has no priority and is listed after the
 * ones that do, in the order it had before.
 *
 * ONE QUEUE AMONG MANY (the author, 2026-12-18: "one now, several later"). A
 * database has one, named `priority`, made the first time something is
 * ordered. Every function takes the queue's name, so a "work" or "home"
 * ordering later is another rune of the same glyph and no new model.
 *
 * A MOVE IS ONE COMMAND. Moving a task between two neighbours writes only ITS
 * edge, at the midpoint of theirs, so two devices that each move a different
 * task merge without touching each other's edges (Void Palabra merges edges
 * one by one). Only when a neighbour has no edge yet, or the gap has worn too
 * thin to halve, does a move renumber the list it was made in: one batch, one
 * undo.
 *
 * Pure: no app, no ImGui. Tested by tests/priority_smoke.cpp. */
#pragma once

#include "voidmaiz/scene.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <optional>
#include <string>
#include <vector>

namespace hormiga::priority {

inline constexpr const char* kGlyph = "priority";    // the rune an order is
inline constexpr const char* kDefault = "priority";  // the database's one queue, by name
inline constexpr const char* kRelation = "priority"; // the edge into it

/* Its weight in `queue`, or nothing when it has no edge there. */
inline std::optional<double> weight_of(const maiz::Scene& s, const std::string& name,
                                       const std::string& queue = kDefault) {
    for (const std::size_t wi : s.wires_at(name)) {
        const auto& w = s.wires[wi];
        if (w.from == name && w.to == queue && w.relation == kRelation) return w.weight;
    }
    return std::nullopt;
}

/* A weight as the dispatcher reads it: the shortest text that round-trips. */
inline std::string number(double w) {
    char b[32];
    const auto r = std::to_chars(b, b + sizeof b, w);
    return std::string(b, r.ptr);
}

inline std::string link_command(const std::string& name, double w, const std::string& queue = kDefault) {
    return "link " + name + " " + queue + " --relation " + kRelation + " --weight " + number(w);
}
inline std::string unlink_command(const std::string& name, const std::string& queue = kDefault) {
    return "unlink " + name + " " + queue;
}

/* The commands that make `queue` if the database has none yet (the first time
 * anything is ordered). A measure rune with a title, tagged by its type. */
inline std::vector<std::string> ensure_commands(const maiz::Scene& s, const std::string& queue = kDefault,
                                                const std::string& title = "Priority") {
    if (s.find(queue)) return {};
    std::string t = "\"";
    for (const char ch : title) {
        if (ch == '"' || ch == '\\') t += '\\';
        if ((unsigned char)ch >= 0x20) t += ch;
    }
    return {"rune new " + std::string(kGlyph) + " " + queue, "tag " + queue + " +type:" + kGlyph,
            "set " + queue + " title " + t + "\""};
}

/* `list` in priority order: weighted first, highest first; the rest after, in
 * the order they came (a stable sort, so a list already sorted by day keeps
 * that order among the unweighted). */
template <class Node>
inline void sort(const maiz::Scene& s, std::vector<const Node*>& list, const std::string& queue = kDefault) {
    std::vector<std::pair<std::optional<double>, const Node*>> keyed;
    keyed.reserve(list.size());
    for (const Node* n : list) keyed.emplace_back(weight_of(s, n->name, queue), n);
    std::stable_sort(keyed.begin(), keyed.end(), [](const auto& a, const auto& b) {
        if (a.first.has_value() != b.first.has_value()) return a.first.has_value();
        return a.first && *a.first > *b.first;
    });
    for (std::size_t i = 0; i < keyed.size(); ++i) list[i] = keyed[i].second;
}

/* NUMBERING `order` as it stands (highest first): n, n-1, … 1, writing only the
 * edges that change, and the queue's rune first if it does not exist. What a
 * move falls back on, and what puts an unordered list in order as shown. */
inline std::vector<std::string> number_commands(const maiz::Scene& s, const std::vector<std::string>& order,
                                                const std::string& queue = kDefault) {
    std::vector<std::string> c = ensure_commands(s, queue);
    const double n = (double)order.size();
    for (std::size_t i = 0; i < order.size(); ++i) {
        const double want = n - (double)i;
        const auto had = weight_of(s, order[i], queue);
        if (!had || *had != want) c.push_back(link_command(order[i], want, queue));
    }
    return c;
}

/* MOVING `names[from]` to position `to` (both indexes into `names`, which is
 * the list as shown, highest first). The commands that do it, empty when it
 * does not move. One `link` when both new neighbours already have weights and
 * the midpoint is distinct; otherwise every name in the list is renumbered in
 * its new order (n, n-1, … 1), writing only the edges that change. The queue's
 * own rune is made first if it does not exist. */
inline std::vector<std::string> move_commands(const maiz::Scene& s, const std::vector<std::string>& names,
                                              std::size_t from, std::size_t to, const std::string& queue = kDefault) {
    if (from >= names.size() || to >= names.size() || from == to) return {};
    std::vector<std::string> order = names;
    const std::string moved = order[from];
    order.erase(order.begin() + (std::ptrdiff_t)from);
    order.insert(order.begin() + (std::ptrdiff_t)to, moved);

    std::vector<std::string> c = ensure_commands(s, queue);
    const auto above = to > 0 ? weight_of(s, order[to - 1], queue) : std::nullopt;
    const auto below = to + 1 < order.size() ? weight_of(s, order[to + 1], queue) : std::nullopt;
    const bool has_above = to > 0, has_below = to + 1 < order.size();
    std::optional<double> w;
    if (has_above && has_below && above && below) w = (*above + *below) / 2.0;
    else if (!has_above && below) w = *below + 1.0;
    else if (!has_below && above) w = *above - 1.0;
    const bool fits = w && std::isfinite(*w) && (!has_above || *w < *above - 1e-9) && (!has_below || *w > *below + 1e-9);
    if (fits) {
        c.push_back(link_command(moved, *w, queue));
        return c;
    }
    return number_commands(s, order, queue);
}

} // namespace hormiga::priority
