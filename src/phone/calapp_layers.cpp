/* phone/calapp_layers.cpp — Hormiga Calendar's layers (2026-12-04, round two).
 *
 * The author: "select layers and depending on what i have selected, the items
 * that i create (like the events or tasks) will be on that layer"; layers get "a
 * little edit button, so i can edit their name, color, and also give them tags.
 * Layers should be able to bestow tags onto the things underneath it as well".
 *
 * A layer is a `calview` rune (its filter decides what is on it). In the drawer
 * each is a row of three:
 *
 *   the eye     shown or hidden on this device (calendar.hidden)
 *   the name    tap: new things go on it; again: not (calendar.into)
 *   the pencil  its page: name, colour, the tags it gives, what is on it
 *
 * The tags a layer GIVES are its `bestows` field, the map shapes' mechanism
 * (domain/bestow.hpp): putting a thing on the layer writes them with the
 * layer's own tag, "Give them to the N already on it" writes them onto what was
 * there before, and the tag editor's "given by" names the layer. */
#include "phone/calapp.hpp"

#include "domain/bestow.hpp"

#include <cfloat>

using namespace hormiga::phone;
using CalUi = HormigaApp::PhoneUi::CalUi;
using hormiga::phone::cal::Layer;
namespace bw = hormiga::bestow;
namespace tk = hormiga::tasks;

bool hormiga::phone::cal::simple_tag(const std::string& f) {
    if (f.empty()) return false;
    for (const char ch : f)
        if (!(std::isalnum((unsigned char)ch) || ch == ':' || ch == '-' || ch == '_' || ch == '.')) return false;
    return true;
}

namespace {

std::string hex_of(unsigned c) {
    char b[8];
    std::snprintf(b, sizeof b, "#%02x%02x%02x", c & 0xff, (c >> 8) & 0xff, (c >> 16) & 0xff);
    return b;
}

/* The tags a layer puts on a thing: its own (when its filter is one tag) and the
 * ones it gives. */
std::vector<std::string> tags_of_layer(const maiz::SceneNode& layer) {
    std::vector<std::string> t;
    const std::string filter = hormiga::temper::field_value(layer, "filter");
    if (hormiga::phone::cal::simple_tag(filter)) t.push_back(filter);
    for (const auto& g : bw::written_tags(layer)) // a `color:` it gives is live, never written
        if (std::find(t.begin(), t.end(), g) == t.end()) t.push_back(g);
    return t;
}

} // namespace

std::string CalUi::layer_tag_command(HormigaApp& app, CalUi& c, const std::string& name,
                                     const std::set<std::string>& on_layers) {
    (void)c;
    std::vector<std::string> tags;
    for (const auto& l : on_layers)
        if (const maiz::SceneNode* L = app.scene.find(l); L && L->glyph == "calview")
            for (const auto& t : tags_of_layer(*L))
                if (std::find(tags.begin(), tags.end(), t) == tags.end()) tags.push_back(t);
    if (tags.empty()) return {};
    std::string cmd = "tag " + name;
    for (const auto& t : tags) cmd += " +" + t;
    return cmd;
}

/* ── THE DRAWER'S LAYERS ──────────────────────────────────────────────────── */
void CalUi::drawer_layers(HormigaApp& app, PhoneUi& ph, CalUi& c) {
    const float dp = ph.dp;
    ImGui::SeparatorText("Layers");
    const auto ls = layers(app, c);
    const float rh = ImGui::GetFrameHeight() * 1.15f, eye_w = rh * 1.1f, pen_w = rh * 1.1f;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    for (const Layer& L : ls) {
        ImGui::PushID(L.name.c_str());
        const ImVec2 p = ImGui::GetCursorScreenPos();
        const float W = ImGui::GetContentRegionAvail().x;
        // the eye, in the layer's colour: shown or hidden here
        if (ImGui::InvisibleButton("##eye", ImVec2(eye_w, rh))) {
            if (L.shown) c.hidden.insert(L.name);
            else c.hidden.erase(L.name);
            save_prefs(c);
        }
        {
            const char* icon = L.shown ? ICON_FA_EYE : ICON_FA_EYE_SLASH;
            const ImVec2 s = ImGui::CalcTextSize(icon);
            dl->AddText(ImVec2(p.x + (eye_w - s.x) * 0.5f, p.y + (rh - s.y) * 0.5f),
                        L.shown ? L.col : ImGui::GetColorU32(ImGuiCol_TextDisabled), icon);
        }
        // the name: selected for new things (a tick, and the row in its colour)
        ImGui::SameLine(0, 0);
        const ImVec2 n0 = ImGui::GetCursorScreenPos();
        const float nw = std::max(40.0f * dp, W - eye_w - pen_w);
        if (ImGui::InvisibleButton("##into", ImVec2(nw, rh))) {
            if (L.into) c.into.erase(L.name);
            else c.into.insert(L.name);
            save_prefs(c);
        }
        if (L.into)
            dl->AddRectFilled(n0, ImVec2(n0.x + nw, n0.y + rh), (L.col & 0x00ffffffu) | 0x40000000u, 6.0f * dp);
        else if (ImGui::IsItemHovered())
            dl->AddRectFilled(n0, ImVec2(n0.x + nw, n0.y + rh), ImGui::GetColorU32(ImGuiCol_HeaderHovered), 6.0f * dp);
        dl->PushClipRect(n0, ImVec2(n0.x + nw - 4.0f * dp, n0.y + rh), true);
        const float ty = n0.y + (rh - ImGui::GetFontSize()) * 0.5f;
        dl->AddText(ImVec2(n0.x + 6.0f * dp, ty),
                    ImGui::GetColorU32(L.shown ? ImGuiCol_Text : ImGuiCol_TextDisabled), L.title.c_str());
        if (L.into) {
            const ImVec2 s = ImGui::CalcTextSize(ICON_FA_CHECK);
            dl->AddText(ImVec2(n0.x + nw - s.x - 8.0f * dp, ty), L.col, ICON_FA_CHECK);
        }
        dl->PopClipRect();
        // the pencil: its page
        ImGui::SameLine(0, 0);
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
        if (ImGui::Button(ICON_FA_PEN "##edit", ImVec2(pen_w, rh))) {
            ph.screen = kCalendar;
            ph.stacks[kCalendar].push("layer:" + L.name);
            c.layer_title[0] = 0; // the page fills it
            c.drawer = false;
        }
        ImGui::PopStyleColor();
        ImGui::PopID();
    }
    {
        const bool shown = !c.hidden.count("");
        const ImVec2 p = ImGui::GetCursorScreenPos();
        if (ImGui::InvisibleButton("##eye-rest", ImVec2(eye_w, rh))) {
            if (shown) c.hidden.insert("");
            else c.hidden.erase("");
            save_prefs(c);
        }
        const char* icon = shown ? ICON_FA_EYE : ICON_FA_EYE_SLASH;
        const ImVec2 s = ImGui::CalcTextSize(icon);
        dl->AddText(ImVec2(p.x + (eye_w - s.x) * 0.5f, p.y + (rh - s.y) * 0.5f),
                    ImGui::GetColorU32(shown ? ImGuiCol_Text : ImGuiCol_TextDisabled), icon);
        ImGui::SameLine(0, 0);
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled(" %s", ls.empty() ? "Everything" : "Everything else");
    }
    if (!ls.empty())
        ImGui::TextDisabled(c.into.empty() ? "Tap a layer: new things go on it." : "New things go on the ticked layers.");
    if (ImGui::Selectable(ICON_FA_PLUS "    New layer", false, 0, ImVec2(0, ImGui::GetFrameHeight()))) {
        // its colour: the first one no layer has yet
        unsigned col = hormiga::phone::cal::kLayerColours[ls.size() % 8];
        for (const unsigned k : hormiga::phone::cal::kLayerColours)
            if (std::none_of(ls.begin(), ls.end(), [&](const Layer& L) { return L.col == k; })) {
                col = k;
                break;
            }
        const std::string name = app.mint_name("layer");
        const std::vector<std::string> cmds = {"rune new calview " + name, "tag " + name + " +type:calview",
                                               "set " + name + " title " + text_arg("New layer"),
                                               "set " + name + " filter " + text_arg("layer:" + name),
                                               "set " + name + " kind \"all\"",
                                               "set " + name + " color " + text_arg(hex_of(col))};
        if (app.dispatch_and_reproject(maiz::compile_commit(cmds)).ok) {
            ph.screen = kCalendar;
            ph.stacks[kCalendar].push("layer:" + name);
            c.layer_title[0] = 0;
            c.drawer = false;
        }
    }
}

/* ── ONE LAYER'S PAGE ─────────────────────────────────────────────────────── */
void CalUi::layer_page(HormigaApp& app, PhoneUi& ph, CalUi& c, Frame& f, const std::string& name) {
    const maiz::SceneNode* n = app.scene.find(name);
    if (!n) {
        maiz::dim_wrapped("This layer was removed, here or on another device.");
        return;
    }
    static std::string loaded;
    if (loaded != name || !c.layer_title[0]) {
        loaded = name;
        std::snprintf(c.layer_title, sizeof c.layer_title, "%s", hormiga::temper::field_value(*n, "title").c_str());
        std::snprintf(c.layer_filter, sizeof c.layer_filter, "%s", hormiga::temper::field_value(*n, "filter").c_str());
        std::snprintf(c.layer_gives, sizeof c.layer_gives, "%s", bw::join_bestowed(bw::bestowed_tags(*n)).c_str());
    }
    ImGui::TextDisabled("Name");
    ImGui::SetNextItemWidth(-FLT_MIN);
    ImGui::InputText("##ltitle", c.layer_title, sizeof c.layer_title);
    maiz::text_input_kind(maiz::InputKind::Text, maiz::InputAction::Done);
    if (ImGui::IsItemDeactivatedAfterEdit()) f.out.push_back("set " + name + " title " + text_arg(c.layer_title));

    ImGui::TextDisabled("Colour");
    unsigned cur = 0;
    color_value(hormiga::temper::field_value(*n, "color"), cur);
    const float s = ImGui::GetFrameHeight() * 1.2f;
    for (int i = 0; i < 8; ++i) {
        const unsigned k = hormiga::phone::cal::kLayerColours[i];
        if (i % 4) ImGui::SameLine();
        ImGui::PushID(i);
        const ImVec2 p = ImGui::GetCursorScreenPos();
        if (ImGui::InvisibleButton("##col", ImVec2(s, s))) f.out.push_back("set " + name + " color " + text_arg(hex_of(k)));
        ImGui::GetWindowDrawList()->AddCircleFilled(ImVec2(p.x + s * 0.5f, p.y + s * 0.5f), s * 0.4f, k);
        if ((cur | 0xff000000u) == k)
            ImGui::GetWindowDrawList()->AddCircle(ImVec2(p.x + s * 0.5f, p.y + s * 0.5f), s * 0.48f,
                                                  ImGui::GetColorU32(ImGuiCol_Text), 0, 2.0f * ph.dp);
        ImGui::PopID();
    }

    ImGui::Spacing();
    bool into = c.into.count(name) > 0;
    if (ImGui::Checkbox("New things go on it", &into)) {
        if (into) c.into.insert(name);
        else c.into.erase(name);
        save_prefs(c);
    }
    bool shown = !c.hidden.count(name);
    if (ImGui::Checkbox("Shown on this device", &shown)) {
        if (shown) c.hidden.erase(name);
        else c.hidden.insert(name);
        save_prefs(c);
    }

    /* THE TAGS IT GIVES: what is on it carries them (a map shape's `bestows`). */
    ImGui::SeparatorText("Tags it gives");
    ImGui::SetNextItemWidth(-FLT_MIN);
    ImGui::InputTextWithHint("##gives", "school, volunteers", c.layer_gives, sizeof c.layer_gives);
    maiz::text_input_kind(maiz::InputKind::Text, maiz::InputAction::Done);
    if (ImGui::IsItemDeactivatedAfterEdit()) {
        maiz::SceneNode probe;
        maiz::SceneField bf;
        bf.key = "bestows";
        bf.value_json = tk::json_text(c.layer_gives);
        probe.fields.push_back(bf);
        const std::string v = bw::join_bestowed(bw::bestowed_tags(probe));
        f.out.push_back("set " + name + " bestows " + text_arg(v));
        std::snprintf(c.layer_gives, sizeof c.layer_gives, "%s", v.c_str());
    }
    maiz::dim_wrapped("Everything put on this layer carries these tags, as a place on the map gives its tags to "
                      "what is inside it.");
    {
        // what is on it already and lacks one of them (counted when something changes),
        // from the ONE list of what a giver covers (bestow::receivers, kept per change),
        // and only the tags a giver writes: its colour is given live
        static std::string for_layer;
        static unsigned for_gen = ~0u;
        static std::vector<std::string> lacking;
        const auto gives = bw::written_tags(*n);
        if (for_layer != name || for_gen != app.model_gen) {
            for_layer = name;
            for_gen = app.model_gen;
            lacking.clear();
            if (!gives.empty())
                for (const std::string& rn : bw::receivers_memo(app.scene, *n, app.model_gen))
                    if (const maiz::SceneNode* r = app.scene.find(rn))
                        for (const auto& t : gives)
                            if (!tk::tagged(*r, t.c_str())) {
                                lacking.push_back(r->name);
                                break;
                            }
        }
        if (!lacking.empty()) {
            const std::string label = std::string(ICON_FA_TAGS "  Give them to the ") + std::to_string(lacking.size()) +
                                      (lacking.size() == 1 ? " already on it" : " already on it");
            if (ImGui::Button(label.c_str(), ImVec2(-FLT_MIN, 0))) {
                std::vector<std::string> cmds;
                for (const auto& r : lacking) {
                    const maiz::SceneNode* rn = app.scene.find(r);
                    if (!rn) continue;
                    std::string cmd = "tag " + r;
                    for (const auto& t : gives)
                        if (!tk::tagged(*rn, t.c_str())) cmd += " +" + t;
                    cmds.push_back(cmd);
                }
                if (!cmds.empty()) {
                    f.out.push_back(maiz::compile_commit(cmds));
                    maiz::show_snackbar(ph.snack, "Tagged " + std::to_string(cmds.size()), "UNDO");
                }
            }
        }
    }

    ImGui::SeparatorText("What is on it");
    const std::string filter = hormiga::temper::field_value(*n, "filter");
    if (hormiga::phone::cal::simple_tag(filter))
        maiz::dim_wrapped(("Things tagged " + filter + ". Put one on this layer from its page, or select the layer "
                           "before making it.")
                              .c_str());
    else if (filter.empty())
        maiz::dim_wrapped("Everything on the calendar.");
    else
        maiz::dim_wrapped("Things that match this query:");
    if (ImGui::TreeNode("The query (advanced)")) {
        ImGui::SetNextItemWidth(-FLT_MIN);
        ImGui::InputText("##lfilter", c.layer_filter, sizeof c.layer_filter);
        if (ImGui::IsItemDeactivatedAfterEdit())
            f.out.push_back("set " + name + " filter " + text_arg(c.layer_filter));
        maiz::dim_wrapped("A tag (school), a tag and a value (status:open), AND / OR / NOT between them.");
        ImGui::TreePop();
    }
    ImGui::Spacing();
    if (c.confirm_delete == name) {
        if (ImGui::Button(ICON_FA_TRASH "  Remove the layer (what is on it stays)", ImVec2(-FLT_MIN, 0))) {
            f.out.push_back("rm " + name);
            f.stack->pop();
            c.confirm_delete.clear();
            c.into.erase(name);
            save_prefs(c);
            maiz::show_snackbar(ph.snack, "Layer removed", "UNDO");
        }
    } else if (ImGui::Button(ICON_FA_TRASH "  Remove", ImVec2(-FLT_MIN, 0))) {
        c.confirm_delete = name;
    }
}
