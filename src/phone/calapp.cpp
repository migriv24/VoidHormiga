/* phone/calapp.cpp — Hormiga Calendar's shell (2026-12-04): the top bar, the
 * drawer, the month search, the + and the routes; what is on the calendar
 * over a range of days, and the layers that decide it. See calapp.hpp. */
#include "phone/calapp.hpp"

#include "domain/date_query.hpp" // today_days
#include "domain/naming.hpp"
#include "render/app_icon.hpp"  // the blue square, in the drawer's head
#include "voidmaiz/project.hpp" // node_matches

#include <cfloat>
#include <cmath>
#include <map>
#include <sstream>

using namespace hormiga::phone;
using CalUi = HormigaApp::PhoneUi::CalUi;
using hormiga::phone::cal::Layer;
using hormiga::phone::cal::Occ;
namespace tl = hormiga::timeline;
namespace tk = hormiga::tasks;

namespace {

constexpr ImGuiWindowFlags kChrome = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                                     ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
                                     ImGuiWindowFlags_NoSavedSettings;

std::string hex_of(unsigned c) {
    char b[8];
    std::snprintf(b, sizeof b, "#%02x%02x%02x", c & 0xff, (c >> 8) & 0xff, (c >> 16) & 0xff);
    return b;
}

/* A layer's filter is a single tag ("layer:school") when the page can put an
 * entry on it by tagging it; a richer query is shown, never written to. */
bool simple_tag(const std::string& f) {
    if (f.empty()) return false;
    for (const char ch : f)
        if (!(std::isalnum((unsigned char)ch) || ch == ':' || ch == '-' || ch == '_' || ch == '.')) return false;
    return true;
}

const char* view_icon(tl::View v) {
    switch (v) {
    case tl::View::Schedule: return ICON_FA_LIST;
    case tl::View::Day: return ICON_FA_CALENDAR_DAY;
    case tl::View::ThreeDay: return ICON_FA_TABLE_COLUMNS;
    case tl::View::Week: return ICON_FA_CALENDAR_WEEK;
    case tl::View::Month: return ICON_FA_TABLE_CELLS;
    default: return ICON_FA_TIMELINE;
    }
}

} // namespace

/* ── ENTRY ────────────────────────────────────────────────────────────────── */
void HormigaApp::PhoneUi::cal_app(HormigaApp& app, PhoneUi& ph) {
    if (!ph.cal_ui) ph.cal_ui = std::make_shared<CalUi>();
    CalUi& c = *ph.cal_ui;
    if (!c.prefs_loaded) {
        c.prefs_loaded = true;
        const auto st = hormiga::app_settings::load();
        auto pref = [&](const char* k) {
            const auto it = st.prefs.find(std::string("calendar.") + k);
            return it == st.prefs.end() ? std::string() : it->second;
        };
        c.week_start = pref("week_start") == "1" ? 1 : 0;
        c.show_done = pref("show_done") != "0";
        std::istringstream hidden(pref("hidden"));
        for (std::string line; std::getline(hidden, line);) c.hidden.insert(line == "-" ? std::string() : line);
        // "open up with a calendar view of the current month" (the author)
        c.anchor = hormiga::today_days();
        c.view = tl::View::Month;
        if (ph.screen != kCalendar && !flavor_allows(ph.flavor, ph.screen)) ph.screen = kCalendar;
    }
    CalUi::frame(app, ph, c);
}

void CalUi::save_prefs(CalUi& c) {
    auto st = hormiga::app_settings::load();
    st.prefs["calendar.week_start"] = c.week_start ? "1" : "0";
    st.prefs["calendar.show_done"] = c.show_done ? "1" : "0";
    std::string hidden;
    for (const auto& h : c.hidden) hidden += (h.empty() ? std::string("-") : h) + "\n";
    st.prefs["calendar.hidden"] = hidden;
    hormiga::app_settings::save(st);
    c.cached_gen = ~0u; // what is shown changed
}

void CalUi::go(CalUi& c, View v, long long day) {
    c.view = v;
    c.anchor = day;
    c.hours_scrolled = false;
    c.strip_all = false;
    c.schedule_days = 120;
    if (v == View::Year) c.year_from = c.year_to = 0;
}

/* ── THE FRAME ────────────────────────────────────────────────────────────── */
void CalUi::frame(HormigaApp& app, PhoneUi& ph, CalUi& c) {
    const float dp = ph.dp;
    if (ph.screen != kCalendar && ph.screen != kTasks && ph.screen != kMigos && ph.screen != kMigas &&
        ph.screen != kSettings && ph.screen != kProfile)
        ph.screen = kCalendar;

    // Back: the drawer, then the search, then the page, then the view, in that order
    if (back_pressed()) {
        if (c.drawer) c.drawer = false;
        else if (c.find_open) c.find_open = false, c.find[0] = 0;
        else if (ph.stacks[ph.screen].pop()) {
        } else if (ph.screen != kCalendar) ph.screen = kCalendar;
        else if (c.view != View::Month) go(c, View::Month, c.anchor);
    }

    Frame f;
    f.stack = &ph.stacks[ph.screen];
    f.route = f.stack->top();
    const bool is_detail = f.route.rfind("detail:", 0) == 0;
    const std::string rune = is_detail ? f.route.substr(7) : std::string();

    /* AN ENTRY MADE AND LEFT WITHOUT A TITLE IS REMOVED, as a calendar
     * discards an event closed unsaved; the snackbar can bring it back. */
    if (!c.fresh.empty() && f.route != "detail:" + c.fresh) {
        if (const maiz::SceneNode* n = app.scene.find(c.fresh))
            if (hormiga::temper::field_value(*n, hormiga::naming::title_field(n->glyph).c_str()).empty()) {
                f.out.push_back("rm " + c.fresh);
                maiz::show_snackbar(ph.snack, n->glyph == "task" ? "Removed the untitled task"
                                                                 : "Removed the untitled event",
                                    "UNDO");
            }
        c.fresh.clear();
    }

    // the calendar reads the organization's mantle
    if ((ph.screen == kCalendar || ph.screen == kTasks) && app.scene.mantle != kDataMantle &&
        ImGui::GetTime() - ph.use_failed_at > 5.0)
        if (!app.dispatch_and_reproject(std::string("use ") + kDataMantle).ok) ph.use_failed_at = ImGui::GetTime();
    app.section = Data;
    if (!is_detail) app.ed.selection.clear();
    else app.ed.selection = {rune};

    // ── the top ──────────────────────────────────────────────────────────────
    const maiz::SceneNode* open_node = is_detail ? app.scene.find(rune) : nullptr;
    const bool calendar_root = ph.screen == kCalendar && !is_detail && f.route == "list";
    if (calendar_root) {
        top_bar(app, ph, c, f);
    } else {
        std::string title = is_detail ? (open_node ? title_of(*open_node) : std::string("Removed"))
                            : f.route.rfind("layer:", 0) == 0 ? std::string("Layer")
                            : f.route == "more"               ? std::string("All settings")
                            : ph.screen == kSettings          ? std::string("Calendar settings")
                            : ph.screen == kMigos             ? std::string("Sharing")
                            : ph.screen == kMigas             ? std::string("Databases")
                                                              : std::string(screen_info(ph.screen).label);
        if (is_detail && open_node && title.empty()) title = open_node->glyph == "task" ? "Task" : "Event";
        if (begin_app_bar(title.c_str(), true)) {
            if (!f.stack->pop()) ph.screen = kCalendar;
        }
        if (ph.screen == kTasks && !is_detail) {
            ImGui::SameLine(std::max(ImGui::GetCursorPosX(), ImGui::GetWindowContentRegionMax().x -
                                                                 ImGui::CalcTextSize(ICON_FA_CALENDAR_DAYS " Calendar").x -
                                                                 ImGui::GetStyle().FramePadding.x * 2));
            if (ImGui::SmallButton(ICON_FA_CALENDAR_DAYS " Calendar")) ph.screen = kCalendar;
        }
        end_app_bar();
    }

    // ── the body ─────────────────────────────────────────────────────────────
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(vp->WorkPos);
    ImGui::SetNextWindowSize(
        ImVec2(vp->WorkSize.x, std::max(120.0f, vp->WorkSize.y - std::max(0.0f, ph.text_session.covered_px))));
    {
        const std::string key = "cal:" + std::to_string(ph.screen) + ":" + f.route + ":" +
                                (calendar_root ? tl::view_key(c.view) : "");
        if (key != ph.scroll_key) {
            if (ImGuiWindow* w = ImGui::FindWindowByName("##cal-body"))
                if (!ph.scroll_key.empty()) ph.scroll_at[ph.scroll_key] = w->Scroll.y;
            auto was = ph.scroll_at.find(key);
            ImGui::SetNextWindowScroll(ImVec2(0.0f, was == ph.scroll_at.end() ? 0.0f : was->second));
            ph.scroll_key = key;
        }
    }
    // Month and the timed views fill the screen and scroll inside themselves
    const bool fixed = calendar_root && (c.view == View::Month || tl::view_days(c.view) > 0);
    if (fixed) ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::Begin("##cal-body", nullptr,
                 kChrome | ImGuiWindowFlags_NoBringToFrontOnFocus |
                     (fixed ? ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse : 0));
    if (fixed) ImGui::PopStyleVar();

    if (is_detail) {
        if (open_node) entry_page(app, ph, c, f, *open_node);
        else {
            maiz::dim_wrapped("This was removed, here or on another device.");
            if (ImGui::Button("Back")) f.stack->pop();
        }
    } else if (f.route.rfind("layer:", 0) == 0) {
        layer_page(app, ph, c, f, f.route.substr(6));
    } else if (ph.screen == kCalendar) {
        switch (c.view) {
        case View::Month: month(app, ph, c, f); break;
        case View::Year: year(app, ph, c, f); break;
        case View::Schedule: schedule(app, ph, c, f); break;
        default: hours(app, ph, c, f, tl::view_days(c.view)); break;
        }
    } else if (ph.screen == kTasks) {
        PhoneUi::tasks(app, ph, f);
    } else if (ph.screen == kSettings) {
        if (f.route == "more") PhoneUi::settings(app, ph, f);
        else settings_page(app, ph, c, f);
    } else if (ph.screen == kMigos) {
        PhoneUi::migos(app, ph, f);
    } else if (ph.screen == kMigas) {
        PhoneUi::migas(app, ph, f);
    } else if (ph.screen == kProfile) {
        PhoneUi::profile(app, ph, f);
    }
    ImGui::End();

    if (calendar_root || (ph.screen == kTasks && f.route == "list")) add_button(app, ph, c, f);
    if (calendar_root && c.find_open) find_results(app, ph, c);
    drawer_panel(app, ph, c, f);

    for (const auto& cmd : f.out) app.dispatch_and_reproject(cmd);
    if (maiz::draw_snackbar(ph.snack)) app.dispatch_and_reproject("undo");
    (void)dp;
}

/* ── THE TOP BAR: ≡, the month, the search for a month, today, Tasks ─────── */
void CalUi::top_bar(HormigaApp& app, PhoneUi& ph, CalUi& c, Frame&) {
    (void)app;
    const ImGuiStyle& st = ImGui::GetStyle();
    const float h = std::max(ImGui::GetFrameHeight(), ImGui::GetFontSize() * 1.3f + st.FramePadding.y * 2.0f) +
                    st.WindowPadding.y * 2.0f;
    ImGui::BeginViewportSideBar("##cal-top", ImGui::GetMainViewport(), ImGuiDir_Up, h,
                                ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse |
                                    ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoCollapse);
    const long long today = hormiga::today_days();
    const tl::Ymd a = tl::ymd_of(c.anchor), t = tl::ymd_of(today);
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
    ImGui::AlignTextToFramePadding();
    if (ImGui::Button(ICON_FA_BARS "##drawer", ImVec2(ImGui::GetFrameHeight() * 1.2f, 0))) c.drawer = true;
    ImGui::PopStyleColor();
    ImGui::SameLine();

    // the month's name (the year's, in Year), and the year when it is not this one
    std::string full, shrt;
    if (c.view == View::Year) {
        full = shrt = std::to_string(a.y);
    } else {
        full = std::string(tl::month_name(a.m)) + (a.y != t.y ? " " + std::to_string(a.y) : "");
        shrt = std::string(tl::month_short(a.m)) + (a.y != t.y ? " " + std::to_string(a.y) : std::string());
    }
    /* WHAT GIVES WAY ON A NARROW PHONE, in order: the word "Tasks" (its icon
     * stays, still a button), then the month's long name. The search keeps
     * room for a few letters. */
    const float search_min = 96.0f * ph.dp, title_scale = 1.2f;
    const float today_w = ImGui::GetFrameHeight() * 1.2f + st.ItemSpacing.x;
    const float tasks_full = ImGui::CalcTextSize(ICON_FA_LIST_CHECK " Tasks").x + st.FramePadding.x * 2 + st.ItemSpacing.x;
    const float tasks_icon = ImGui::CalcTextSize(ICON_FA_LIST_CHECK).x + st.FramePadding.x * 2 + st.ItemSpacing.x;
    const float row = ImGui::GetContentRegionAvail().x - st.ItemSpacing.x;
    ImGui::PushFont(nullptr, ImGui::GetFontSize() * title_scale);
    const float full_w = ImGui::CalcTextSize(full.c_str()).x, short_w = ImGui::CalcTextSize(shrt.c_str()).x;
    bool tasks_word = true;
    std::string name = full;
    if (row - full_w - today_w - tasks_full < search_min) tasks_word = false;
    if (!tasks_word && row - full_w - today_w - tasks_icon < search_min) name = shrt;
    (void)short_w;
    c.tasks_word = tasks_word;
    const float right_w = today_w + (tasks_word ? tasks_full : tasks_icon);
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(name.c_str());
    ImGui::PopFont();
    ImGui::SameLine();

    // THE SEARCH THAT FINDS A MONTH: "march", "mar 2027", "2027", "next month"
    ImGui::SetNextItemWidth(std::max(60.0f * ph.dp, ImGui::GetContentRegionAvail().x - right_w));
    const bool enter = ImGui::InputTextWithHint("##find", ICON_FA_MAGNIFYING_GLASS " Find a month", c.find,
                                                sizeof c.find, ImGuiInputTextFlags_EnterReturnsTrue);
    maiz::text_input_kind(maiz::InputKind::Text, maiz::InputAction::Search);
    if (ImGui::IsItemActive() || c.find[0]) c.find_open = true;
    if (enter) {
        const auto hits = tl::find_months(c.find, t.y, t.m);
        if (!hits.empty()) {
            const auto& hit = hits.front();
            go(c, hit.year_only ? View::Year : View::Month,
               hormiga::days_from_civil(hit.y, hit.m, hit.y == t.y && hit.m == t.m ? t.d : 1));
            c.find[0] = 0;
            c.find_open = false;
        }
    }
    ImGui::SameLine();

    // today: the calendar's icon with today's date in it
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
    const ImVec2 tp = ImGui::GetCursorScreenPos();
    const float tw = ImGui::GetFrameHeight() * 1.2f;
    if (ImGui::Button("##today", ImVec2(tw, 0))) go(c, c.view, today);
    ImGui::PopStyleColor();
    {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const float s = ImGui::GetFrameHeight() * 0.62f;
        const ImVec2 cc(tp.x + tw * 0.5f, tp.y + ImGui::GetFrameHeight() * 0.5f);
        const ImU32 ink = ImGui::GetColorU32(ImGuiCol_Text);
        dl->AddRect(ImVec2(cc.x - s * 0.5f, cc.y - s * 0.5f), ImVec2(cc.x + s * 0.5f, cc.y + s * 0.5f), ink, 3.0f * ph.dp,
                    0, 1.6f * ph.dp);
        dl->AddLine(ImVec2(cc.x - s * 0.5f, cc.y - s * 0.22f), ImVec2(cc.x + s * 0.5f, cc.y - s * 0.22f), ink,
                    1.6f * ph.dp);
        const std::string n = std::to_string(t.d);
        ImGui::PushFont(nullptr, ImGui::GetFontSize() * 0.72f);
        const ImVec2 ns = ImGui::CalcTextSize(n.c_str());
        dl->AddText(ImVec2(cc.x - ns.x * 0.5f, cc.y - s * 0.22f + (s * 0.72f - ns.y) * 0.5f), ink, n.c_str());
        ImGui::PopFont();
    }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Today");
    ImGui::SameLine();
    if (ImGui::Button(c.tasks_word ? ICON_FA_LIST_CHECK " Tasks" : ICON_FA_LIST_CHECK "##tasks")) ph.screen = kTasks;
    if (!c.tasks_word && ImGui::IsItemHovered()) ImGui::SetTooltip("Open tasks");

    // the bar's lower edge
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 p = ImGui::GetWindowPos(), s = ImGui::GetWindowSize();
    dl->AddLine(ImVec2(p.x, p.y + s.y - 1), ImVec2(p.x + s.x, p.y + s.y - 1), ImGui::GetColorU32(ImGuiCol_Border));
    ImGui::End();
}

/* What the search found: the months it reads as, then entries whose title
 * holds the words (a month is often looked for by what happened in it). */
void CalUi::find_results(HormigaApp& app, PhoneUi& ph, CalUi& c) {
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    const tl::Ymd t = tl::ymd_of(hormiga::today_days());
    const auto hits = tl::find_months(c.find, t.y, t.m);
    static std::string asked;
    static unsigned asked_gen = ~0u;
    static std::vector<std::string> found; // rune names
    if (asked != c.find || asked_gen != app.model_gen) {
        asked = c.find;
        asked_gen = app.model_gen;
        found.clear();
        const std::string q = tl::lowered(c.find);
        if (q.size() >= 2)
            for (const auto& n : app.scene.nodes) {
                if (found.size() >= 8) break;
                if (n.glyph != "event" && n.glyph != "task" && n.glyph != "incident") continue;
                if (hormiga::temper::field_value(n, "date").empty()) continue;
                if (tl::lowered(title_of(n)).find(q) != std::string::npos) found.push_back(n.name);
            }
    }
    if (hits.empty() && found.empty() && !c.find[0]) return;
    ImGui::SetNextWindowPos(vp->WorkPos);
    ImGui::SetNextWindowSize(ImVec2(vp->WorkSize.x, 0));
    ImGui::Begin("##cal-find", nullptr, kChrome | ImGuiWindowFlags_AlwaysAutoResize);
    for (const auto& h : hits) {
        const std::string label = h.year_only ? ICON_FA_TIMELINE "  " + std::to_string(h.y) + " (the year)"
                                              : std::string(ICON_FA_TABLE_CELLS "  ") + tl::month_name(h.m) + " " +
                                                    std::to_string(h.y);
        if (ImGui::Selectable(label.c_str(), false, 0, ImVec2(0, ImGui::GetFrameHeight()))) {
            go(c, h.year_only ? View::Year : View::Month,
               hormiga::days_from_civil(h.y, h.m, h.y == t.y && h.m == t.m ? t.d : 1));
            c.find[0] = 0;
            c.find_open = false;
        }
    }
    for (const auto& name : found) {
        const maiz::SceneNode* n = app.scene.find(name);
        if (!n) continue;
        long long day = 0;
        if (!tk::day_of(*n, day)) continue;
        const std::string label = std::string(ICON_FA_CALENDAR_DAY "  ") + title_of(*n) + "   " +
                                  tl::span_label({day, day});
        ImGui::PushID(name.c_str());
        if (ImGui::Selectable(label.c_str(), false, 0, ImVec2(0, ImGui::GetFrameHeight()))) {
            go(c, View::Day, day);
            c.find[0] = 0;
            c.find_open = false;
        }
        ImGui::PopID();
    }
    if (hits.empty() && found.empty())
        ImGui::TextDisabled("Type a month (\"march\", \"mar 2027\"), a year, or \"next month\".");
    if (ImGui::SmallButton("Close")) c.find[0] = 0, c.find_open = false;
    ImGui::End();
    (void)ph;
}

/* ── THE DRAWER: the views, the layers, then everything else ─────────────── */
void CalUi::drawer_panel(HormigaApp& app, PhoneUi& ph, CalUi& c, Frame& f) {
    const float dt = ImGui::GetIO().DeltaTime;
    const float target = c.drawer ? 1.0f : 0.0f;
    // a fixed quick slide (about a sixth of a second), the same on any frame rate
    c.drawer_t = target > c.drawer_t ? std::min(target, c.drawer_t + dt * 6.0f) : std::max(target, c.drawer_t - dt * 6.0f);
    if (c.drawer_t <= 0.0f) return;
    const float dp = ph.dp;
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    const float w = std::min(320.0f * dp, vp->Size.x * 0.85f);

    // the scrim: dims the calendar, and a tap on it closes the drawer
    ImGui::SetNextWindowPos(vp->Pos);
    ImGui::SetNextWindowSize(vp->Size);
    ImGui::SetNextWindowBgAlpha(0.0f);
    ImGui::Begin("##cal-scrim", nullptr, kChrome | ImGuiWindowFlags_NoScrollbar);
    ImGui::GetWindowDrawList()->AddRectFilled(vp->Pos, ImVec2(vp->Pos.x + vp->Size.x, vp->Pos.y + vp->Size.y),
                                              IM_COL32(0, 0, 0, (int)(110 * c.drawer_t)));
    ImGui::SetCursorScreenPos(vp->Pos);
    if (ImGui::InvisibleButton("##scrim", vp->Size)) c.drawer = false;
    ImGui::End();

    ImGui::SetNextWindowPos(ImVec2(vp->Pos.x - w * (1.0f - c.drawer_t), vp->Pos.y));
    ImGui::SetNextWindowSize(ImVec2(w, vp->Size.y));
    if (c.drawer) ImGui::SetNextWindowFocus();
    ImGui::Begin("##cal-drawer", nullptr, kChrome);
    // keep clear of the status bar: the work area starts below it
    ImGui::Dummy(ImVec2(0, std::max(0.0f, vp->WorkPos.y - vp->Pos.y)));
    {
        // the app's own mark beside its name
        const float s = ImGui::GetFrameHeight();
        const ImVec2 p = ImGui::GetCursorScreenPos();
        ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(p.x + s * 0.15f, p.y + s * 0.15f),
                                                  ImVec2(p.x + s * 0.85f, p.y + s * 0.85f),
                                                  IM_COL32(0x2f, 0x7f, 0xd8, 255), s * 0.12f);
        ImGui::Dummy(ImVec2(s, s));
        ImGui::SameLine();
        ImGui::AlignTextToFramePadding();
        ImGui::PushFont(nullptr, ImGui::GetFontSize() * 1.15f);
        ImGui::TextUnformatted("Hormiga Calendar");
        ImGui::PopFont();
    }
    ImGui::Spacing();
    auto row = [&](const char* icon, const char* label, bool on) {
        if (on) ImGui::PushStyleColor(ImGuiCol_Header, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
        const bool hit = ImGui::Selectable((std::string(icon) + "    " + label).c_str(), on, 0,
                                           ImVec2(0, ImGui::GetFrameHeight() * 1.1f));
        if (on) ImGui::PopStyleColor();
        return hit;
    };
    for (const View v : tl::kViews)
        if (row(view_icon(v), tl::view_label(v), ph.screen == kCalendar && c.view == v)) {
            go(c, v, v == View::Schedule && c.view == View::Month ? std::max(c.anchor, hormiga::today_days()) : c.anchor);
            ph.screen = kCalendar;
            ph.stacks[kCalendar].reset();
            c.drawer = false;
        }

    /* THE LAYERS: calendars switched on and off on this device. A layer is a
     * `calview` rune, so it syncs, undoes and is shared like any rune; which
     * ones are switched off is this person's view, kept on this device. */
    ImGui::SeparatorText("Layers");
    const auto ls = layers(app, c);
    for (const Layer& L : ls) {
        ImGui::PushID(L.name.c_str());
        bool shown = L.shown;
        ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1, 1, 1, 1));
        ImGui::PushStyleColor(ImGuiCol_FrameBg, ImGui::ColorConvertU32ToFloat4(L.col));
        ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImGui::ColorConvertU32ToFloat4(L.col));
        if (ImGui::Checkbox("##shown", &shown)) {
            if (shown) c.hidden.erase(L.name);
            else c.hidden.insert(L.name);
            save_prefs(c);
        }
        ImGui::PopStyleColor(3);
        ImGui::SameLine();
        if (ImGui::Selectable(L.title.c_str(), false, 0, ImVec2(0, ImGui::GetFrameHeight()))) {
            ph.screen = kCalendar;
            ph.stacks[kCalendar].push("layer:" + L.name);
            c.drawer = false;
        }
        ImGui::PopID();
    }
    {
        bool shown = !c.hidden.count("");
        if (ImGui::Checkbox(ls.empty() ? "Everything" : "Everything else", &shown)) {
            if (shown) c.hidden.erase("");
            else c.hidden.insert("");
            save_prefs(c);
        }
    }
    if (ImGui::Selectable(ICON_FA_PLUS "    New layer", false, 0, ImVec2(0, ImGui::GetFrameHeight()))) {
        // its colour: the first one no layer has yet
        unsigned col = hormiga::phone::cal::kLayerColours[ls.size() % 8];
        for (const unsigned k : hormiga::phone::cal::kLayerColours)
            if (std::none_of(ls.begin(), ls.end(), [&](const Layer& L) { return L.col == k; })) {
                col = k;
                break;
            }
        const std::string slug = "layer-" + std::to_string(ls.size() + 1);
        const std::string name = app.mint_name("layer");
        const std::vector<std::string> cmds = {"rune new calview " + name, "tag " + name + " +type:calview",
                                               "set " + name + " title " + text_arg("New layer"),
                                               "set " + name + " filter " + text_arg("layer:" + name),
                                               "set " + name + " kind \"all\"",
                                               "set " + name + " color " + text_arg(hex_of(col))};
        if (app.dispatch_and_reproject(maiz::compile_commit(cmds)).ok) {
            ph.screen = kCalendar;
            ph.stacks[kCalendar].push("layer:" + name);
            c.layer_title[0] = 0; // the page fills it
            c.drawer = false;
        }
        (void)slug;
    }

    ImGui::SeparatorText("");
    if (row(ICON_FA_LIST_CHECK, "Tasks", ph.screen == kTasks)) ph.screen = kTasks, c.drawer = false;
    if (row(ICON_FA_GEAR, "Settings", ph.screen == kSettings)) {
        ph.screen = kSettings;
        ph.stacks[kSettings].reset();
        c.drawer = false;
    }
    if (row(ICON_FA_USERS, "Sharing", ph.screen == kMigos)) ph.screen = kMigos, c.drawer = false;
    if (row(ICON_FA_DATABASE, "Databases", ph.screen == kMigas)) ph.screen = kMigas, c.drawer = false;
    if (row(ICON_FA_USER, "Profile", ph.screen == kProfile)) ph.screen = kProfile, c.drawer = false;
    ImGui::End();
    (void)f;
}

/* ── THE + ────────────────────────────────────────────────────────────────── */
void CalUi::add_button(HormigaApp& app, PhoneUi& ph, CalUi& c, Frame&) {
    if (ph.screen == kTasks) {
        if (maiz::fab(ICON_FA_PLUS "##task")) {
            const std::string made = make(app, c, true, -1, -1);
            if (!made.empty()) ph.stacks[kTasks].push("detail:" + made);
        }
        return;
    }
    const int pick = maiz::speed_dial("##cal-add", ICON_FA_PLUS, {"Event", "Task"}, ph.dial_open);
    if (pick < 0) return;
    ph.dial_open = false;
    // on the day in view, at the next hour when it is today
    const long long today = hormiga::today_days();
    long long day = c.anchor;
    if (c.view == View::Month || c.view == View::Year || c.view == View::Schedule)
        day = tl::ymd_of(c.anchor).m == tl::ymd_of(today).m && tl::ymd_of(c.anchor).y == tl::ymd_of(today).y
                  ? today
                  : c.anchor;
    int minute = -1;
    if (pick == 0) {
        const std::string now = hormiga::local_stamp();
        const int h = std::atoi(now.c_str() + 11);
        minute = day == today ? std::min(23, h + 1) * 60 : 9 * 60;
    }
    const std::string made = make(app, c, pick == 1, day, minute);
    if (!made.empty()) ph.stacks[kCalendar].push("detail:" + made);
}

std::string CalUi::make(HormigaApp& app, CalUi& c, bool task, long long day, int minute) {
    if (app.scene.mantle != kDataMantle) app.dispatch_and_reproject(std::string("use ") + kDataMantle);
    const std::string glyph = task ? tk::kGlyph : "event";
    const std::string name = app.mint_name(glyph);
    std::vector<std::string> cmds = {"rune new " + glyph + " " + name,
                                     "tag " + name + " +type:" + glyph + (task ? std::string(" +") + tk::kTaskTag : "")};
    if (day >= 0) { // -1: a task for someday
        const tl::Ymd d = tl::ymd_of(day);
        cmds.push_back("set " + name + " date \"" + tk::iso(d.y, d.m, d.d) + "\"");
    }
    if (minute >= 0 && day >= 0) {
        cmds.push_back("set " + name + " start_time \"" + tl::hhmm(minute) + "\"");
        cmds.push_back("set " + name + " end_time \"" + tl::hhmm(std::min(minute + 60, 23 * 60 + 59)) + "\"");
    }
    const maiz::Result r = app.dispatch_and_reproject(maiz::compile_commit(cmds));
    if (!r.ok) {
        app.toast("could not add it: " + r.text(), true);
        return {};
    }
    c.editing.clear(); // the page reads it fresh
    c.fresh = name;
    return name;
}

/* ── WHAT IS ON THE CALENDAR ──────────────────────────────────────────────── */
std::vector<Layer> CalUi::layers(HormigaApp& app, CalUi& c) {
    static const maiz::SceneNode* base = nullptr;
    static std::size_t count = ~std::size_t(0);
    static unsigned gen = ~0u;
    static std::vector<std::size_t> idx;
    if (base != app.scene.nodes.data() || count != app.scene.nodes.size() || gen != app.model_gen) {
        base = app.scene.nodes.data();
        count = app.scene.nodes.size();
        gen = app.model_gen;
        idx.clear();
        for (std::size_t i = 0; i < app.scene.nodes.size(); ++i)
            if (app.scene.nodes[i].glyph == "calview") idx.push_back(i);
    }
    std::vector<Layer> out;
    for (const std::size_t i : idx) {
        const maiz::SceneNode& n = app.scene.nodes[i];
        Layer L;
        L.node = &n;
        L.name = n.name;
        L.title = hormiga::temper::field_value(n, "title");
        if (L.title.empty()) L.title = n.name;
        L.filter = hormiga::temper::field_value(n, "filter");
        L.kind = hormiga::temper::field_value(n, "kind");
        L.col = 0xffd87f2f; // #2f7fd8, the Calendar's blue
        unsigned col = L.col;
        if (color_value(hormiga::temper::field_value(n, "color"), col)) L.col = col;
        L.shown = !c.hidden.count(n.name);
        out.push_back(L);
    }
    return out;
}

namespace {
bool layer_has(const Layer& L, const maiz::SceneNode& n) {
    if (L.kind == "events" && n.glyph != "event") return false;
    if (L.kind == "incidents" && n.glyph != "incident") return false;
    return L.filter.empty() || maiz::node_matches(L.filter, n);
}
} // namespace

const std::vector<Occ>& CalUi::range(HormigaApp& app, CalUi& c, long long d0, long long d1) {
    const auto ls = layers(app, c);
    std::size_t lsig = c.hidden.size() * 131 + ls.size() * 7 + (c.show_done ? 1 : 0);
    for (const auto& h : c.hidden) lsig = lsig * 31 + std::hash<std::string>{}(h);
    if (c.cached_d0 == d0 && c.cached_d1 == d1 && c.cached_gen == app.model_gen && c.cached_layers == lsig &&
        (c.cached.empty() || true))
        return c.cached;
    c.cached_d0 = d0, c.cached_d1 = d1, c.cached_gen = app.model_gen, c.cached_layers = lsig;
    c.cached.clear();
    std::map<const maiz::SceneNode*, std::size_t> open_span; // a span still running, by its rune
    for (long long day = d0; day <= d1; ++day) {
        const tl::Ymd ymd = tl::ymd_of(day);
        for (const auto& e : app.cal_entries_on(ymd.y, ymd.m, ymd.d)) {
            const maiz::SceneNode& n = *e.node;
            const bool task = tk::is_task(n), done = task && tk::is_done(n);
            if (done && !c.show_done) continue;
            // its layers: shown when any of them is, or when it is on none and "everything else" is
            unsigned col = e.col;
            bool on_any = false, shown = false;
            for (const Layer& L : ls)
                if (layer_has(L, n)) {
                    if (!on_any || (L.shown && !shown)) col = L.col;
                    on_any = true;
                    shown |= L.shown;
                }
            if (!on_any) shown = !c.hidden.count("");
            if (!shown) continue;
            const bool spans = !hormiga::temper::field_value(n, "end_date").empty() && !done;
            const bool repeats = !hormiga::temper::field_value(n, "rrule").empty();
            if (spans) {
                auto it = open_span.find(&n);
                if (it != open_span.end() && (!repeats || c.cached[it->second].span.d1 == day - 1)) {
                    if (repeats) c.cached[it->second].span.d1 = day; // an occurrence, grown a day at a time
                    continue; // a single span is whole already
                }
            }
            Occ o;
            o.node = &n;
            o.col = e.incident ? 0xff3232c8 : col;
            o.incident = e.incident;
            o.task = task;
            o.done = done;
            o.title = (e.incident ? "! " : "") + title_of(n);
            o.span = {day, day, -1, -1, 0};
            if (done && tk::done_minute(n) >= 0) {
                o.span.t0 = tk::done_minute(n);
                o.span.t1 = o.span.t0 + 30;
            } else if (!spans) {
                std::string st = hormiga::temper::field_value(n, "start_time");
                if (st.empty() && e.incident) st = hormiga::temper::field_value(n, "time");
                o.span.t0 = tl::parse_minutes(st);
                o.span.t1 = tl::parse_minutes(hormiga::temper::field_value(n, "end_time"));
                if (o.span.t0 >= 0 && o.span.t1 <= o.span.t0) o.span.t1 = std::min(o.span.t0 + 60, 24 * 60);
            }
            /* A SINGLE SPAN KEEPS ITS OWN FIRST AND LAST DAY, not the range's:
             * the year that starts inside a degree says "(cont.)", and Schedule
             * says "day 95 of 1369", not "day 1". */
            long long own0 = 0, own1 = 0;
            if (spans && !repeats && tk::day_of(n, own0)) {
                const tl::Ymd l = tl::ymd_of(own0);
                int ly = 0, lm = 0, ld = 0;
                if (hormiga::parse_iso_date(hormiga::temper::field_value(n, "end_date"), ly, lm, ld))
                    own1 = hormiga::days_from_civil(ly, lm, ld);
                if (own1 >= own0) o.span.d0 = own0, o.span.d1 = own1;
                (void)l;
            }
            if (spans) open_span[&n] = c.cached.size();
            c.cached.push_back(o);
        }
    }
    for (std::size_t i = 0; i < c.cached.size(); ++i) c.cached[i].span.key = (int)i;
    return c.cached;
}

/* A HORIZONTAL SWIPE over a view steps it: on release, a drag mostly sideways
 * and longer than a thumb's width. A wheel steps it too, on a desktop. */
int CalUi::swipe_step(CalUi& c, ImVec2 p0, ImVec2 p1, float dp) {
    const ImGuiIO& io = ImGui::GetIO();
    const bool inside = io.MousePos.x >= p0.x && io.MousePos.x < p1.x && io.MousePos.y >= p0.y && io.MousePos.y < p1.y;
    if (ImGui::IsMouseClicked(0) && inside && ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem |
                                                                     ImGuiHoveredFlags_ChildWindows))
        c.swiping = true;
    int step = 0;
    if (c.swiping) {
        const ImVec2 d = ImGui::GetMouseDragDelta(0, 0.0f);
        c.swipe_dx = d.x;
        if (ImGui::IsMouseReleased(0)) {
            if (std::fabs(d.x) > 64.0f * dp && std::fabs(d.x) > 1.6f * std::fabs(d.y)) step = d.x < 0 ? 1 : -1;
            c.swiping = false;
            c.swipe_dx = 0.0f;
        }
    }
    if (!step && inside && ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows) && io.MouseWheel != 0.0f &&
        !io.KeyCtrl)
        step = io.MouseWheel < 0 ? 1 : -1;
    return step;
}

/* ── THE CALENDAR'S SETTINGS ──────────────────────────────────────────────── */
void CalUi::settings_page(HormigaApp& app, PhoneUi& ph, CalUi& c, Frame& f) {
    ImGui::SeparatorText("Weeks");
    int ws = c.week_start;
    if (maiz::segmented("##ws", {"Sunday first", "Monday first"}, ws) && ws != c.week_start) {
        c.week_start = ws;
        save_prefs(c);
    }
    ImGui::SeparatorText("Time");
    bool h24 = app.clock24;
    if (ImGui::Checkbox("24-hour clock", &h24)) {
        app.clock24 = h24;
        f.out.push_back(std::string("config set ui.clock24 \"") + (h24 ? "1" : "0") + "\"");
    }
    ImGui::SeparatorText("Tasks");
    if (ImGui::Checkbox("Show finished tasks on the calendar", &c.show_done)) save_prefs(c);
    maiz::dim_wrapped("A finished task sits on the calendar at the moment it was ticked.");
    ImGui::SeparatorText("Layers");
    maiz::dim_wrapped("Layers are in the menu (" ICON_FA_BARS "), under the views: switch one off to hide what is on "
                      "it, tap its name to change it. Which ones are off is kept on this device only.");
    ImGui::Spacing();
    if (ImGui::Button(ICON_FA_GEAR "  All settings", ImVec2(-FLT_MIN, 0))) f.stack->push("more");
    (void)ph;
}

/* ── ONE LAYER ────────────────────────────────────────────────────────────── */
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

    ImGui::SeparatorText("What is on it");
    const std::string filter = hormiga::temper::field_value(*n, "filter");
    if (simple_tag(filter))
        maiz::dim_wrapped(("Entries tagged " + filter + ". Put an entry on this layer from its page, under Layer.").c_str());
    else if (filter.empty())
        maiz::dim_wrapped("Everything on the calendar.");
    else
        maiz::dim_wrapped("Entries that match this query:");
    if (ImGui::TreeNode("The query (advanced)")) {
        ImGui::SetNextItemWidth(-FLT_MIN);
        ImGui::InputText("##lfilter", c.layer_filter, sizeof c.layer_filter);
        if (ImGui::IsItemDeactivatedAfterEdit())
            f.out.push_back("set " + name + " filter " + text_arg(c.layer_filter));
        maiz::dim_wrapped("A tag (school), a tag and a value (status:open), AND / OR / NOT between them.");
        ImGui::TreePop();
    }
    ImGui::Spacing();
    bool shown = !c.hidden.count(name);
    if (ImGui::Checkbox("Shown on this device", &shown)) {
        if (shown) c.hidden.erase(name);
        else c.hidden.insert(name);
        save_prefs(c);
    }
    ImGui::Spacing();
    if (c.confirm_delete == name) {
        if (ImGui::Button(ICON_FA_TRASH "  Remove the layer (its entries stay)", ImVec2(-FLT_MIN, 0))) {
            f.out.push_back("rm " + name);
            f.stack->pop();
            c.confirm_delete.clear();
            maiz::show_snackbar(ph.snack, "Layer removed", "UNDO");
        }
    } else if (ImGui::Button(ICON_FA_TRASH "  Remove", ImVec2(-FLT_MIN, 0))) {
        c.confirm_delete = name;
    }
}
