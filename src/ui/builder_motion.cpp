/* ui/builder_motion.cpp — motion, reactions and layers in the Builder
 * (2026-12-05, okf/concepts/website/motion.md and layers.md).
 *
 * The author: the new website features have to be "properly implemented in
 * the GUI as well for the document builder", not only in the renderer. Every
 * control here writes the same fields a template or a transcript writes, as a
 * dispatcher command (`set <block> <field> "<value>"`), so a choice made by
 * hand replays headless like any other edit (CLAUDE.md rule 3), and every list
 * is render/web_motion.hpp's own vocabulary: the Builder can offer nothing the
 * renderer does not know, and the renderer nothing the Builder cannot set.
 *
 *   draw_band_motion       a ROW's layout (layers, deck, pinned), height, video,
 *                          and its photo's drift and scroll speed
 *   draw_motion_inspector  a BLOCK's entrance, delay, loop, hover, reaction,
 *                          depth and blend; and in a layered row, its place,
 *                          dragged on a small picture of the frame
 *   hormiga_icon_search    the icon picker's search across every symbol
 *
 * A slider writes ONE command when it is let go, not one per frame of the
 * drag: the log is the history (rule 3), and sixty `set`s for one gesture
 * would make undo walk through every one of them.
 */
#include "app/app_internal.hpp"
#include "domain/doc_actions.hpp" // doc_field_int
#include "render/icon_set.hpp"
#include "render/web_motion.hpp"
#include "lucide_icons.hpp"

#include <algorithm>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

namespace mo = hormiga::motion;

/* The icon picker's search (ui/builder_ext.cpp calls it). The grid there is
 * the curated list: an emoji for the newsletter and a glyph this app can draw.
 * The website carries the whole Lucide set, so a store can have its shopping
 * bag and a clinic its stethoscope; they are searched by name here and drawn
 * on the page, and an email shows nothing for them (render/icon_set.hpp). */
std::string hormiga_icon_search(const std::string& id, const std::string& cur, float width) {
    static std::map<std::string, std::string> queries;
    std::string& q = queries[id];
    char qb[64];
    std::snprintf(qb, sizeof qb, "%s", q.c_str());
    ImGui::SetNextItemWidth(width);
    if (ImGui::InputTextWithHint("##iconfind", "search every symbol (website only)...", qb, sizeof qb)) q = qb;
    if (q.empty()) return {};
    std::string pick;
    int shown = 0, total = 0;
    for (int k = 0; k < hormiga::icons::count(); ++k) {
        const char* nm = hormiga::icons::name_at(k);
        if (std::string(nm).find(q) == std::string::npos) continue;
        ++total;
        if (shown >= 48) continue;
        if (shown++ % 3 != 0) ImGui::SameLine();
        if (ImGui::Selectable(nm, cur == nm, 0, ImVec2(width / 3.2f, 0))) pick = nm;
        if (ImGui::IsItemHovered() && !*hormiga::iconset::emoji(nm))
            ImGui::SetTooltip("drawn on the website; a newsletter shows no symbol for it");
    }
    if (total > shown) ImGui::TextDisabled("%d more: type more of the name", total - shown);
    if (total == 0) ImGui::TextDisabled("no symbol has that in its name");
    return pick;
}

namespace {

constexpr float kLabelW = 118.0f;

void label(const char* text) {
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(text);
    ImGui::SameLine(kLabelW);
    ImGui::SetNextItemWidth(-1);
}

/* A combo over one of web_motion.hpp's word lists. `none_label` names the
 * empty value for a list that has no "" entry of its own. */
template <size_t N>
bool word_combo(const char* text, const char* id, const mo::Word (&list)[N], const std::string& cur,
                std::string* out, const char* none_label = nullptr) {
    const mo::Word* w = mo::find(list, cur);
    const std::string prev = w ? std::string(w->label)
                               : cur.empty() ? std::string(none_label ? none_label : "None")
                                             : cur + " (not a word Hormiga knows)";
    bool changed = false;
    label(text);
    if (ImGui::BeginCombo(id, prev.c_str())) {
        if (none_label && ImGui::Selectable(none_label, cur.empty())) *out = "", changed = true;
        for (const mo::Word& x : list) {
            if (ImGui::Selectable(x.label, cur == x.value)) *out = x.value, changed = true;
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", x.about);
        }
        ImGui::EndCombo();
    }
    if (w && ImGui::IsItemHovered()) ImGui::SetTooltip("%s", w->about);
    return changed;
}

/* A slider that commits once, when it is let go. While it is held, its value
 * lives here rather than in the field, so the drag does not snap back to the
 * stored value every frame. */
bool slider(const char* text, const char* id, const std::string& key, const std::string& stored, float lo, float hi,
            float def, const char* fmt, std::string* out) {
    static std::map<std::string, float> live;
    float v = def;
    if (auto it = live.find(key); it != live.end()) v = it->second;
    else if (!stored.empty()) v = (float)mo::clamp_num(stored, lo, hi, def);
    label(text);
    ImGui::SliderFloat(id, &v, lo, hi, fmt);
    if (ImGui::IsItemActive()) live[key] = v;
    if (ImGui::IsItemDeactivatedAfterEdit()) {
        live.erase(key);
        char b[32];
        std::snprintf(b, sizeof b, "%g", (double)v);
        *out = b;
        return true;
    }
    if (!ImGui::IsItemActive()) live.erase(key);
    return false;
}

/* A text field that commits once, when it is left. While it is being typed in,
 * its text lives here (so it may be emptied, or half a word). */
bool text_field(const char* id, const std::string& key, const std::string& stored, const char* hint,
                std::string* out) {
    static std::map<std::string, std::string> live;
    auto it = live.find(key);
    char b[200];
    std::snprintf(b, sizeof b, "%s", it != live.end() ? it->second.c_str() : stored.c_str());
    if (ImGui::InputTextWithHint(id, hint, b, sizeof b)) live[key] = b;
    if (ImGui::IsItemDeactivated())
        if (auto f = live.find(key); f != live.end()) {
            *out = f->second;
            live.erase(f);
            return *out != stored;
        }
    return false;
}

bool is_headed(const std::string& glyph) {
    return glyph == "hero" || glyph == "section_header" || glyph == "narrative" || glyph == "image_text" ||
           glyph == "feature" || glyph == "quote";
}

} // namespace

/* ── A ROW: its layout and its moving ground ─────────────────────────────── */
void HormigaApp::draw_band_motion(const maiz::SceneNode& sel, int myrow, const std::string& mypage) {
    auto set_row = [&](const char* field, const std::string& val) {
        for (const auto& n : scene.nodes)
            if (n.glyph != "page" && hormiga::doc_field_int(n, "row", -2) == myrow &&
                field_value(n, "page") == mypage)
                pending_cmds.push_back("set " + n.name + " " + field + " " + text_arg(val));
    };
    ImGui::PushID("bandmotion");
    std::string v;
    const std::string lay = field_value(sel, "band_layout");
    if (word_combo("Layout", "##blayout", mo::kBandLayouts, lay, &v)) set_row("band_layout", v);
    if (lay == "stack")
        ImGui::TextDisabled("every block of this row is a layer in one frame:\n"
                            "place each under Motion & interaction > Layer");
    else if (lay == "pin")
        ImGui::TextDisabled("the page holds while this row slides sideways;\n"
                            "a phone, and less motion, get a swipeable row");
    if (lay == "stack" || lay == "pin") {
        const std::string stored = field_value(sel, "band_height");
        label("Height");
        if (text_field("##bheight", sel.name + "/band_height", stored, "e.g. 80vh or 560", &v) &&
            (v.empty() || !mo::css_length(v).empty()))
            set_row("band_height", v);
        if (!stored.empty() && mo::css_length(stored).empty())
            ImGui::TextColored(ImVec4(0.9f, 0.55f, 0.3f, 1), "'%s' is not a length; the default is used",
                               stored.c_str());
    }
    if (!field_value(sel, "band_image").empty()) {
        if (word_combo("Photo moves", "##bdrift", mo::kDrifts, field_value(sel, "band_drift"), &v))
            set_row("band_drift", v);
        if (slider("Photo scroll", "##bspeed", sel.name + "/band_speed", field_value(sel, "band_speed"), -2, 2, 0,
                   "%.1f", &v))
            set_row("band_speed", v == "0" ? "" : v);
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("the photo moves at its own speed as the page scrolls (parallax);\n"
                              "0 = it scrolls with the page");
    }
    {
        label("Video behind");
        if (text_field("##bvideo", sel.name + "/band_video", field_value(sel, "band_video"),
                       "a silent .mp4 or .webm beside the database", &v))
            set_row("band_video", v);
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("plays muted, looping, behind the row; the background image is\n"
                              "its poster. It stops off screen, and never plays for a visitor\n"
                              "who asks for less motion or less data");
    }
    ImGui::PopID();
}

/* ── A BLOCK: how it arrives, moves, answers and sits ────────────────────── */
void HormigaApp::draw_motion_inspector(const maiz::SceneNode& sel) {
    if (sel.glyph == "page" || sel.glyph == "footer") return;
    ImGui::PushID("motion");
    ImGui::SeparatorText("Motion & interaction");
    auto set = [&](const char* field, const std::string& val) {
        pending_cmds.push_back("set " + sel.name + " " + field + " " + text_arg(val));
    };
    std::string v;

    // ENTRANCE, or a heading's text preset
    const std::string m = field_value(sel, "motion");
    const mo::Word* mw = mo::find(mo::kEntrances, m);
    if (!mw) mw = mo::find(mo::kTextPresets, m);
    label("Arrives");
    if (ImGui::BeginCombo("##entrance", mw ? mw->label : m.c_str())) {
        for (const mo::Word& x : mo::kEntrances) {
            if (ImGui::Selectable(x.label, m == x.value)) set("motion", x.value);
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", x.about);
        }
        if (is_headed(sel.glyph)) {
            ImGui::SeparatorText("its heading");
            for (const mo::Word& x : mo::kTextPresets) {
                if (ImGui::Selectable(x.label, m == x.value)) set("motion", x.value);
                if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", x.about);
            }
        }
        ImGui::EndCombo();
    }
    if (m == "rotate-words")
        ImGui::TextDisabled("write the changing words in brackets:\n  Made [well / slowly / by hand]");
    else if (m == "highlight")
        ImGui::TextDisabled("mark the words with stars: Find your *shelf*\n(no stars: the whole heading)");
    if (slider("Delay (ms)", "##delay", sel.name + "/motion_delay", field_value(sel, "motion_delay"), 0, 3000, 0,
               "%.0f", &v))
        set("motion_delay", v == "0" ? "" : v);
    if (slider("One by one (ms)", "##stagger", sel.name + "/motion_stagger", field_value(sel, "motion_stagger"), 0,
               400, 0, "%.0f", &v))
        set("motion_stagger", v == "0" ? "" : v);
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("its cards, words or tiles arrive one after another, this far apart;\n"
                          "on the first block of a row, the row's blocks do too");

    // WHILE IT IS THERE
    if (word_combo("Keeps moving", "##loop", mo::kLoops, field_value(sel, "loop"), &v)) set("loop", v);
    if (word_combo("On hover", "##hover", mo::kHovers, field_value(sel, "hover"), &v)) set("hover", v);

    // REACTIONS: this block answers another one
    ImGui::SeparatorText("Reacts to another block");
    const std::string rto = field_value(sel, "react_to");
    const std::string mypage = field_value(sel, "page");
    label("When");
    if (ImGui::BeginCombo("##reactto", rto.empty() ? "(nothing)" : humanize(rto).c_str())) {
        if (ImGui::Selectable("(nothing)", rto.empty())) set("react_to", "");
        for (const auto& n : scene.nodes) {
            if (n.glyph == "page" || n.name == sel.name || field_value(n, "page") != mypage) continue;
            const std::string it = humanize(n.name) + "  (" + n.glyph + ")##" + n.name;
            if (ImGui::Selectable(it.c_str(), rto == n.name)) set("react_to", n.name);
        }
        ImGui::EndCombo();
    }
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("pick a block on this page; when a visitor touches it,\n"
                          "this one does something (a button that makes a picture jump)");
    if (!rto.empty()) {
        if (!scene.find(rto))
            ImGui::TextColored(ImVec4(0.9f, 0.55f, 0.3f, 1), "'%s' is not on this page: it will never react",
                               rto.c_str());
        if (word_combo("is", "##reacton", mo::kTriggers, field_value(sel, "react_on"), &v)) set("react_on", v);
        if (word_combo("it does", "##reaction", mo::kReactions, field_value(sel, "reaction"), &v)) set("reaction", v);
        if (field_value(sel, "reaction").empty())
            ImGui::TextColored(ImVec4(0.9f, 0.55f, 0.3f, 1), "choose what it does");
    }
    // who answers THIS block, said so nobody deletes a trigger by surprise
    for (const auto& n : scene.nodes)
        if (field_value(n, "react_to") == sel.name)
            ImGui::TextDisabled("%s reacts when this is touched", humanize(n.name).c_str());

    // DEPTH
    ImGui::SeparatorText("Depth");
    if (slider("Scroll speed", "##parallax", sel.name + "/parallax", field_value(sel, "parallax"), -2, 2, 0, "%.1f",
               &v))
        set("parallax", v == "0" ? "" : v);
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("moves at its own speed as the page scrolls; above 0 it lags\n"
                          "behind, below 0 it runs ahead");
    if (slider("Follows pointer", "##depth", sel.name + "/depth", field_value(sel, "depth"), 0, 3, 0, "%.1f", &v))
        set("depth", v == "0" ? "" : v);
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("drifts toward the mouse; give the layers of one picture\n"
                          "different amounts and the picture gains depth");
    if (word_combo("Blend", "##blend", mo::kBlends, field_value(sel, "blend"), &v)) set("blend", v);

    // LAYER: its place in a layered row
    const int myrow = hormiga::doc_field_int(sel, "row", -1);
    std::vector<const maiz::SceneNode*> row;
    for (const auto& n : scene.nodes)
        if (n.glyph != "page" && hormiga::doc_field_int(n, "row", -2) == myrow && field_value(n, "page") == mypage)
            row.push_back(&n);
    bool stacked = false;
    for (const auto* n : row) stacked = stacked || field_value(*n, "band_layout") == "stack";
    if (stacked && myrow >= 0) {
        ImGui::SeparatorText("Layer (its place in the frame)");
        /* A small picture of the frame: every layer of the row as a box, this
         * one in colour. Drag it to move it; it is written on release. */
        static std::map<std::string, ImVec2> drag; // the box being dragged, in %
        const float fw = ImGui::GetContentRegionAvail().x, fh = fw * 0.5f;
        const ImVec2 o = ImGui::GetCursorScreenPos();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(o, ImVec2(o.x + fw, o.y + fh), IM_COL32(40, 42, 48, 255), 4);
        auto pct = [](const maiz::SceneNode& n, const char* k, float def) {
            return (float)mo::clamp_num(field_value(n, k), -50, 150, def);
        };
        std::vector<const maiz::SceneNode*> order = row;
        std::stable_sort(order.begin(), order.end(), [&](auto* a, auto* b) {
            return mo::clamp_num(field_value(*a, "layer_z"), -50, 50, 0) <
                   mo::clamp_num(field_value(*b, "layer_z"), -50, 50, 0);
        });
        for (const auto* n : order) {
            const bool placed = !field_value(*n, "layer_x").empty() || !field_value(*n, "layer_y").empty() ||
                                !field_value(*n, "layer_w").empty();
            float x = pct(*n, "layer_x", 0), y = pct(*n, "layer_y", 0), w = pct(*n, "layer_w", placed ? 30 : 100);
            if (n == &sel)
                if (auto it = drag.find(sel.name); it != drag.end()) x = it->second.x, y = it->second.y;
            // a box's height is a guess (a picture's shape is its file's): text runs
            // flat, a picture or a symbol roughly square
            const float hh = !placed ? 100.0f : (n->glyph == "picture" || n->glyph == "icon") ? w * 2.0f : w * 0.5f;
            const ImVec2 a(o.x + fw * x / 100, o.y + fh * y / 100);
            const ImVec2 b(a.x + std::max(6.0f, fw * w / 100), a.y + std::max(6.0f, fh * hh / 100));
            const bool me = n == &sel;
            dl->AddRectFilled(a, b, me ? IM_COL32(230, 120, 60, 170) : IM_COL32(120, 130, 150, 70), 3);
            dl->AddRect(a, b, me ? IM_COL32(255, 160, 90, 255) : IM_COL32(160, 170, 190, 140), 3);
            dl->PushClipRect(a, b, true);
            dl->AddText(ImVec2(a.x + 3, a.y + 2), IM_COL32(235, 235, 240, 220), humanize(n->name).c_str());
            dl->PopClipRect();
        }
        ImGui::InvisibleButton("##layerframe", ImVec2(fw, fh));
        if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left, 1.0f)) {
            ImVec2& d = drag.try_emplace(sel.name, ImVec2(pct(sel, "layer_x", 0), pct(sel, "layer_y", 0))).first->second;
            const ImVec2 md = ImGui::GetIO().MouseDelta;
            d.x = std::clamp(d.x + md.x / fw * 100, -20.0f, 100.0f);
            d.y = std::clamp(d.y + md.y / fh * 100, -20.0f, 100.0f);
        }
        if (ImGui::IsItemDeactivated()) {
            if (auto it = drag.find(sel.name); it != drag.end()) {
                char b[16];
                std::snprintf(b, sizeof b, "%.0f", it->second.x);
                set("layer_x", b);
                std::snprintf(b, sizeof b, "%.0f", it->second.y);
                set("layer_y", b);
                drag.erase(it);
            }
        }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("drag to move %s in the frame", humanize(sel.name).c_str());
        if (slider("Across (%)", "##lx", sel.name + "/layer_x", field_value(sel, "layer_x"), -20, 100, 0, "%.0f", &v))
            set("layer_x", v);
        if (slider("Down (%)", "##ly", sel.name + "/layer_y", field_value(sel, "layer_y"), -20, 100, 0, "%.0f", &v))
            set("layer_y", v);
        if (slider("Width (%)", "##lw", sel.name + "/layer_w", field_value(sel, "layer_w"), 2, 100, 30, "%.0f", &v))
            set("layer_w", v);
        int z = (int)mo::clamp_num(field_value(sel, "layer_z"), -50, 50, 0);
        label("In front of");
        if (ImGui::InputInt("##lz", &z) && z >= -50 && z <= 50) set("layer_z", std::to_string(z));
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("higher numbers sit in front of lower ones");
        if (ImGui::SmallButton("Cover the whole frame")) {
            set("layer_x", "");
            set("layer_y", "");
            set("layer_w", "");
        }
    }
    ImGui::PopID();
}
