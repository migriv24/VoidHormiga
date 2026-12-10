/* phone/calapp_tags.cpp — tags in Hormiga Calendar (2026-12-06, round three).
 *
 * The author: "i would still like to be able to tag an event. when i click on
 * the event and go to its screen, a tag thing would be nice too"; "note how the
 * original hormiga does tag giving, i kinda like that, and i think it would be a
 * good idea to transfer over in a way, but still keeping in mind the UX of the
 * calander app"; and "a task's subtitle should have little tags in them".
 *
 * Hormiga's tag editor (ui/tags.cpp) tells apart a tag a thing carries and a tag
 * something GIVES it (domain/bestow.hpp): a given one is drawn in its giver's
 * colour, has no x (removed here it would only be given back), and a click goes
 * to the giver, where it is changed. A giver's tag the thing lacks is offered,
 * outlined. And the box finds the database's tags as you type. All of it carries
 * over; what changes is the hand it is drawn for:
 *
 *   - the givers here are LAYERS, so a given tag wears its layer's colour and a
 *     tap opens the layer's page;
 *   - chips are finger-sized buttons, wrapped to the screen, and the whole chip
 *     is the x (a snackbar undoes it), not a 12-pixel x beside it;
 *   - suggestions are chips under the box, not a dropdown that a keyboard covers;
 *   - what the Calendar shows elsewhere stays out: its kind, its phase, who may
 *     see it, and the layers' own tags (the Layer row shows those).
 *
 * The field changes nothing itself: it returns "+tag" or "-tag", and the page
 * sends it at once while the edit sheet keeps it until Save. */
#include "phone/calapp.hpp"

#include "domain/bestow.hpp"

#include <algorithm>
#include <cctype>
#include <cfloat>
#include <map>

using namespace hormiga::phone;
using CalUi = HormigaApp::PhoneUi::CalUi;
namespace tk = hormiga::tasks;

namespace {

/* What a person typed, as a tag: "#Field Trip" -> "field-trip". A tag is one
 * word of the `tag` command, so no spaces or quotes. */
std::string tag_from(const std::string& typed) {
    std::string t;
    for (const char ch : typed) {
        const unsigned char u = (unsigned char)ch;
        if (ch == '"' || ch == '\'' || ch == '\\') continue;
        if (std::isspace(u)) t += '-';
        else t += (char)std::tolower(u);
    }
    while (!t.empty() && (t.front() == '#' || t.front() == '+' || t.front() == '-')) t.erase(t.begin());
    while (!t.empty() && t.back() == '-') t.pop_back();
    return t;
}

ImU32 ink_for(ImU32 col) {
    const float lum = 0.299f * (col & 0xff) + 0.587f * ((col >> 8) & 0xff) + 0.114f * ((col >> 16) & 0xff);
    return lum > 160.0f ? IM_COL32(20, 20, 24, 255) : IM_COL32_WHITE;
}

/* The database's tags and how many carry each, gathered when a box asks and
 * kept until the model changes (as ui/widgets.cpp's picker does: once per
 * change, never per frame). A tag only a giver can give is in it, at 0. */
const std::map<std::string, int>& vocabulary(const maiz::Scene& s, unsigned gen) {
    static struct {
        const maiz::SceneNode* base = nullptr;
        std::size_t count = ~std::size_t(0);
        unsigned gen = ~0u;
        std::map<std::string, int> tags;
    } cache;

    if (cache.base != s.nodes.data() || cache.count != s.nodes.size() || cache.gen != gen) {
        cache.base = s.nodes.data();
        cache.count = s.nodes.size();
        cache.gen = gen;
        cache.tags.clear();
        for (const auto& n : s.nodes)
            for (const auto& t : n.tags) ++cache.tags[t];
        if (s.mantle == kDataMantle)
            for (const auto& b : hormiga::bestow::bestowers(s)) cache.tags.emplace(b.tag, 0);
    }
    return cache.tags;
}

/* A chip: a button sized for a finger, placed after the last one when it fits.
 * `fill` 0 = the plain frame colour; `outline` = drawn as an offer, in `fill`,
 * or in the text colour when `fill` is 0 (0 is transparent: a suggestion drawn
 * in it was an invisible button, found in the harness 2026-12-06). */
bool chip(const std::string& label, ImU32 fill, bool outline, bool& first, float dp) {
    if (outline && !fill) fill = ImGui::GetColorU32(ImGuiCol_Text);
    const ImGuiStyle& st = ImGui::GetStyle();
    const ImVec2 pad(10.0f * dp, 7.0f * dp);
    const float w = ImGui::CalcTextSize(label.c_str(), nullptr, true).x + pad.x * 2;
    const float right = ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x;
    if (!first && ImGui::GetItemRectMax().x + st.ItemSpacing.x + w < right) ImGui::SameLine();
    first = false;
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, pad);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 14.0f * dp);
    int colours = 0;
    if (outline) {
        ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.5f * dp);
        ImGui::PushStyleColor(ImGuiCol_Border, fill);
        ImGui::PushStyleColor(ImGuiCol_Button, IM_COL32(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_Text, fill);
        colours = 3;
    } else if (fill) {
        ImGui::PushStyleColor(ImGuiCol_Button, fill);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, fill);
        ImGui::PushStyleColor(ImGuiCol_Text, ink_for(fill));
        colours = 3;
    }
    const bool hit = ImGui::Button(label.c_str());
    ImGui::PopStyleColor(colours);
    ImGui::PopStyleVar(outline ? 3 : 2);
    return hit;
}

} // namespace

bool CalUi::shown_tag(const std::vector<hormiga::phone::cal::Layer>& ls, const std::string& t) {
    if (t.empty() || t == tk::kTaskTag) return false;
    for (const char* ns : {"type:", "status:", "clearance:"})
        if (t.rfind(ns, 0) == 0) return false;
    for (const auto& L : ls)
        if (L.filter == t) return false; // a layer's own tag: the Layer row shows it
    return true;
}

std::string CalUi::tag_field(HormigaApp& app, PhoneUi& ph, CalUi& c, Frame& f, const maiz::SceneNode& n,
                             const std::vector<std::string>& have) {
    const float dp = ph.dp;
    const auto ls = layers(app, c);
    auto layer_named = [&](const std::string& name) -> const hormiga::phone::cal::Layer* {
        for (const auto& L : ls)
            if (L.name == name) return &L;
        return nullptr;
    };
    const std::vector<hormiga::bestow::Bestower>& givers =
        app.scene.mantle == kDataMantle ? hormiga::bestow::covering_memo(app.scene, n, app.model_gen)
                                        : std::vector<hormiga::bestow::Bestower>{};
    auto giver_of = [&](const std::string& t) -> const hormiga::bestow::Bestower* {
        for (const auto& g : givers)
            if (g.tag == t) return &g;
        return nullptr;
    };
    auto holds = [&](const std::string& t) { return std::find(have.begin(), have.end(), t) != have.end(); };
    std::string change;
    bool first = true;
    ImGui::PushID("tags");

    // 1. what it carries: given ones in their giver's colour, its own with an x
    for (const auto& t : have) {
        if (!shown_tag(ls, t)) continue;
        ImGui::PushID(t.c_str());
        if (const auto* g = giver_of(t)) {
            const auto* L = g->glyph == "calview" ? layer_named(g->rune) : nullptr;
            const ImU32 col = L ? L->col : IM_COL32(89, 84, 184, 255); // a map shape's: Hormiga's indigo
            if (chip(std::string(ICON_FA_LINK "  ") + t, col, false, first, dp)) {
                if (L) f.stack->push("layer:" + L->name);
                else maiz::show_snackbar(ph.snack, g->how + ": change it there");
            }
        } else if (chip(t + "  " ICON_FA_XMARK, 0, false, first, dp)) {
            change = "-" + t;
        }
        ImGui::PopID();
    }
    // 2. what a layer over it gives and it lacks: offered, outlined
    for (const auto& g : givers) {
        // a colour a giver gives is given live, never written (bestow::live_only): not offered,
        // as the desktop's tag editor never offered it
        if (holds(g.tag) || !shown_tag(ls, g.tag) || hormiga::bestow::live_only(g.tag)) continue;
        const auto* L = g.glyph == "calview" ? layer_named(g.rune) : nullptr;
        ImGui::PushID(("offer" + g.tag).c_str());
        if (chip(std::string(ICON_FA_PLUS "  ") + g.tag, L ? L->col : IM_COL32(89, 84, 184, 255), true, first, dp))
            change = "+" + g.tag;
        ImGui::PopID();
    }
    if (!first) ImGui::Spacing();

    // 3. the box, and the database's tags as you type
    if (c.tag_add_for != n.name) {
        c.tag_add_for = n.name;
        c.tag_add[0] = 0;
    }
    ImGui::SetNextItemWidth(-FLT_MIN);
    const bool enter = ImGui::InputTextWithHint("##add", ICON_FA_TAG "  Add a tag", c.tag_add, sizeof c.tag_add,
                                                ImGuiInputTextFlags_EnterReturnsTrue);
    maiz::text_input_kind(maiz::InputKind::Text, maiz::InputAction::Done);
    if (ImGui::IsItemActivated()) ImGui::SetScrollHereY(0.25f); // above the keyboard, room for the suggestions
    const bool active = ImGui::IsItemActive();
    const std::string typed = tag_from(c.tag_add);
    if (enter && !typed.empty()) {
        if (!holds(typed)) change = "+" + typed;
        c.tag_add[0] = 0;
    }
    /* Shown while the box is in use, and still through a press that begins
     * outside it: that press ends the box, and suggestions that vanished with it
     * would not be there when the finger lifts (the Save-twice bug, again). */
    static bool was_shown = false;
    const bool show = !typed.empty() || active ||
                      (was_shown && (ImGui::IsMouseDown(0) || ImGui::IsMouseReleased(0)));
    was_shown = show;
    if (show) {
        const auto& vocab = vocabulary(app.scene, app.model_gen);
        std::vector<std::pair<int, std::string>> hits;
        for (const auto& [t, count] : vocab) {
            if (holds(t) || !shown_tag(ls, t)) continue;
            if (!typed.empty() && t.find(typed) == std::string::npos) continue;
            hits.push_back({-(t.rfind(typed, 0) == 0 ? 1000000 : 0) - count, t}); // beginning with it, then most used
        }
        std::sort(hits.begin(), hits.end());
        if (hits.size() > 8) hits.resize(8);
        bool first_hit = true;
        for (const auto& [score, t] : hits) {
            ImGui::PushID(("hit" + t).c_str());
            if (chip(t, 0, true, first_hit, dp)) {
                change = "+" + t;
                c.tag_add[0] = 0;
            }
            ImGui::PopID();
        }
        if (!typed.empty() && !vocab.count(typed)) {
            ImGui::PushID("new");
            if (chip(std::string(ICON_FA_PLUS "  New tag: ") + typed, ImGui::GetColorU32(ImGuiCol_CheckMark), true,
                     first_hit, dp)) {
                change = "+" + typed;
                c.tag_add[0] = 0;
            }
            ImGui::PopID();
        }
    }
    ImGui::PopID();
    return change;
}

void CalUi::tag_pills(ImDrawList* dl, const std::vector<hormiga::phone::cal::Layer>& ls, const maiz::SceneNode& n,
                      float x, float y, float x_max, float dp) {
    const float fs = ImGui::GetFontSize() * 0.78f, padx = 5.0f * dp, h = fs + 4.0f * dp;
    ImFont* font = ImGui::GetFont();
    auto pill = [&](const std::string& text, ImU32 fill, ImU32 ink) {
        if (x >= x_max) return;
        const float w = font->CalcTextSizeA(fs, FLT_MAX, 0.0f, text.c_str()).x + padx * 2;
        dl->AddRectFilled(ImVec2(x, y), ImVec2(x + w, y + h), fill, h * 0.5f);
        dl->AddText(font, fs, ImVec2(x + padx, y + 2.0f * dp), ink, text.c_str());
        x += w + 4.0f * dp;
    };
    for (const auto& L : ls)
        if (hormiga::phone::cal::simple_tag(L.filter) && tk::tagged(n, L.filter.c_str()))
            pill(L.title, L.col, ink_for(L.col));
    const ImU32 plain = ImGui::GetColorU32(ImGuiCol_FrameBg), ink = ImGui::GetColorU32(ImGuiCol_Text);
    for (const auto& t : n.tags)
        if (shown_tag(ls, t)) pill(t, plain, ink);
}
