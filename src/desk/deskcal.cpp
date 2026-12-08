/* desk/deskcal.cpp — Hormiga Calendar's desktop shell (2026-12-07): the menu,
 * the toolbar, the sidebar (a small month, the views, the layers, the rest),
 * the panel on the right (an entry's page, a layer's, Evolve, Trash, settings,
 * or Tasks), the keyboard, the find box, and taking turns with the other apps
 * through the .miga. See deskcal.hpp. */
#include "desk/deskcal.hpp"

#include "domain/date_query.hpp" // today_days, local_stamp
#include "domain/trash.hpp"
#include "platform/app_settings.hpp"
#include "rancho/authority.hpp" // cache_state: did another app change the .miga?

#include <cfloat>
#include <cmath>
#include <sstream>

using namespace hormiga::phone;
using DeskCal = HormigaApp::DeskCal;
using hormiga::phone::cal::Layer;
namespace tl = hormiga::timeline;
namespace fs = std::filesystem;

namespace {

constexpr ImGuiWindowFlags kPane = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                                   ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings |
                                   ImGuiWindowFlags_NoBringToFrontOnFocus;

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
/* The key that opens a view, as Google Calendar's (a layout people know). */
const char* view_key_hint(tl::View v) {
    switch (v) {
    case tl::View::Schedule: return "A";
    case tl::View::Day: return "D";
    case tl::View::ThreeDay: return "X";
    case tl::View::Week: return "W";
    case tl::View::Month: return "M";
    default: return "Y";
    }
}

/* A layer's colour as the field holds it: ImU32 (ABGR) as "#rrggbb", as the phone writes it. */
std::string hex_of(unsigned c) {
    char b[8];
    std::snprintf(b, sizeof b, "#%02x%02x%02x", c & 0xff, (c >> 8) & 0xff, (c >> 16) & 0xff);
    return b;
}

std::string pref(const hormiga::app_settings::Settings& st, const char* k) {
    const auto it = st.prefs.find(std::string("calendar.") + k);
    return it == st.prefs.end() ? std::string() : it->second;
}

} // namespace

/* ── ENTRY ────────────────────────────────────────────────────────────────── */
void HormigaApp::enable_desk_calendar() {
    desk_cal = std::make_shared<DeskCal>();
    phone_flavor = Flavor::Calendar; // the Calendar's blue (apply_theme, app_palette)
    desk_cal->ph.flavor = Flavor::Calendar;
    desk_cal->ph.screen = kCalendar;
    desk_cal->ph.dp = 1.0f;
    desk_cal->ph.cal_ui = std::make_shared<DeskCal::CalUi>();
    if (ImGui::GetCurrentContext()) apply_theme();
}

void HormigaApp::desk_cal_frame() { DeskCal::frame(*this, *desk_cal); }

void DeskCal::save_prefs(DeskCal& d) {
    auto st = hormiga::app_settings::load();
    st.prefs["calendar.desk.side_w"] = std::to_string((int)d.side_w);
    st.prefs["calendar.desk.panel_w"] = std::to_string((int)d.panel_w);
    st.prefs["calendar.desk.sidebar"] = d.sidebar ? "1" : "0";
    st.prefs["calendar.desk.tasks"] = d.tasks ? "1" : "0";
    hormiga::app_settings::save(st);
}

void DeskCal::go(DeskCal& d, View v, long long day) {
    CalUi::go(d.cal(), v, day);
    d.top_for = -1; // the month's weeks go to it
    d.more_day_open.clear();
}

void DeskCal::open(DeskCal& d, Frame& f, const std::string& name) {
    const std::string route = "detail:" + name;
    if (f.stack->top() == route) return;
    // one entry at a time in the panel: opening another replaces it, Back goes to what was under it
    if (f.stack->top().rfind("detail:", 0) == 0) f.stack->pop();
    f.stack->push(route);
    d.selected = name;
}

/* ── THE FRAME ────────────────────────────────────────────────────────────── */
void DeskCal::frame(HormigaApp& app, DeskCal& d) {
    PhoneUi& ph = d.ph;
    CalUi& c = d.cal();
    if (!d.prefs_loaded) { // the Calendar's choices on this computer, read as the phone's are (calapp.cpp)
        d.prefs_loaded = c.prefs_loaded = true;
        const auto st = hormiga::app_settings::load();
        c.week_start = pref(st, "week_start") == "1" ? 1 : 0;
        c.show_done = pref(st, "show_done") != "0";
        std::istringstream hidden(pref(st, "hidden"));
        for (std::string line; std::getline(hidden, line);) c.hidden.insert(line == "-" ? std::string() : line);
        std::istringstream into(pref(st, "into"));
        for (std::string line; std::getline(into, line);)
            if (!line.empty()) c.into.insert(line);
        if (const std::string w = pref(st, "desk.side_w"); !w.empty()) d.side_w = std::clamp((float)std::atof(w.c_str()), 180.0f, 420.0f);
        if (const std::string w = pref(st, "desk.panel_w"); !w.empty()) d.panel_w = std::clamp((float)std::atof(w.c_str()), 300.0f, 640.0f);
        d.sidebar = pref(st, "desk.sidebar") != "0";
        d.tasks = pref(st, "desk.tasks") != "0";
        // "open up with a calendar view of the current month" (the author's brief, kept)
        c.anchor = hormiga::today_days();
        c.view = View::Month;
    }

    Frame f;
    f.stack = &ph.stacks[kCalendar];
    f.route = f.stack->top();
    const bool is_detail = f.route.rfind("detail:", 0) == 0;
    d.selected = is_detail ? f.route.substr(7) : std::string();

    /* AN ENTRY MADE WITH "More..." AND LEFT WITHOUT A TITLE IS REMOVED, as on
     * the phone (calapp.cpp): a calendar discards an event closed unsaved. */
    if (!c.fresh.empty() && f.route != "detail:" + c.fresh) {
        if (const maiz::SceneNode* n = app.scene.find(c.fresh))
            if (hormiga::temper::field_value(*n, hormiga::naming::title_field(n->glyph).c_str()).empty()) {
                f.out.push_back("rm " + c.fresh);
                maiz::show_snackbar(ph.snack, n->glyph == "task" ? "Removed the untitled task" : "Removed the untitled event",
                                    "UNDO");
            }
        c.fresh.clear();
    }

    // the calendar reads the organization's mantle, as the phone's does
    if (app.scene.mantle != kDataMantle && ImGui::GetTime() - ph.use_failed_at > 5.0)
        if (!app.dispatch_and_reproject(std::string("use ") + kDataMantle).ok) ph.use_failed_at = ImGui::GetTime();
    app.section = Data;
    if (is_detail) app.ed.selection = {d.selected};
    else app.ed.selection.clear();

    keyboard(app, d, f);
    menu_bar(app, d, f);
    toolbar(app, d, f);

    // ── the three parts: sidebar | the view | the panel ──────────────────────
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    const ImVec2 p = vp->WorkPos, s = vp->WorkSize;
    const bool page = f.stack->can_pop();
    const bool right_on = page || d.tasks;
    // the view keeps room to be a calendar: the parts give way, the panel first
    float left = d.sidebar ? d.side_w : 0.0f, right = right_on ? d.panel_w : 0.0f;
    const float min_view = 380.0f;
    if (s.x - left - right < min_view) right = std::max(0.0f, std::min(right, s.x - left - min_view));
    if (s.x - left - right < min_view) left = std::max(0.0f, s.x - right - min_view);
    if (left > 0.0f) sidebar_panel(app, d, f, p, ImVec2(left, s.y));
    if (right > 0.0f) right_panel(app, d, f, ImVec2(p.x + s.x - right, p.y), ImVec2(right, s.y));

    ImGui::SetNextWindowPos(ImVec2(p.x + left, p.y));
    ImGui::SetNextWindowSize(ImVec2(std::max(100.0f, s.x - left - right), s.y));
    // Month and the timed views fill the window and scroll inside themselves
    const bool fixed = c.view == View::Month || tl::view_days(c.view) > 0;
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, fixed ? ImVec2(0, 0) : ImVec2(16, 12));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::Begin("##desk-view", nullptr,
                 kPane | (fixed ? ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse : 0));
    ImGui::PopStyleVar(2);
    switch (c.view) {
    case View::Month: month(app, d, f); break;
    case View::Year: CalUi::year(app, ph, c, f); break; // the phone's linear years, as they are
    case View::Schedule: schedule(app, d, f); break;
    default: hours(app, d, f, tl::view_days(c.view)); break;
    }
    ImGui::End();

    if (c.add.open) add_popover(app, d, f);
    shortcuts_window(d);

    // the desktop's own windows (sharing, profile, the databases) and what every frame needs
    app.draw_databases();
    app.draw_share_window(); // also ticks the LAN: members' changes arrive through it
    app.draw_vault_modal();
    app.updates_drain();
    app.devices_frame();
    app.draw_update_modal();
    app.draw_job_overlay();
    app.draw_busy_overlay();
    app.draw_toasts();

    for (const auto& cmd : f.out) app.dispatch_and_reproject(cmd);
    if (maiz::draw_snackbar(ph.snack)) app.dispatch_and_reproject("undo");
    take_turns(app, d);
}

/* ── TAKING TURNS THROUGH THE .miga ──────────────────────────────────────────
 * Hormiga and Hormiga Calendar can be open side by side on one .miga. Each works
 * in a cache of its own (desktop.cpp names the Calendar's), so no two processes
 * write one SQLite file (Q144's rule, kept on the desktop). They meet in the
 * file, as the phone apps do (app/folder_sync.cpp): leaving the front, this app
 * writes what changed here into the .miga, unless another app changed the file
 * meanwhile; coming back, it reads the file again, or merges when both changed. */
void DeskCal::take_turns(HormigaApp& app, DeskCal& d) {
    const bool focused = !ImGui::GetIO().AppFocusLost;
    if (focused == d.was_focused) return;
    d.was_focused = focused;
    if (focused) {
        app.resumed(); // the next frame reads or merges what another app wrote (frame_prelude)
        return;
    }
    if (app.cur_miga.empty() || app.wc.cache.empty() || !app.wc.ahead || app.busy.running()) return;
    const rancho::CacheState st = rancho::cache_state(app.wc.cache);
    if (st == rancho::CacheState::Stale || st == rancho::CacheState::Diverged) return; // coming back merges first
    app.save_database(true);
}

/* ── THE MENU ─────────────────────────────────────────────────────────────── */
void DeskCal::menu_bar(HormigaApp& app, DeskCal& d, Frame& f) {
    CalUi& c = d.cal();
    if (!ImGui::BeginMainMenuBar()) return;
    if (ImGui::BeginMenu("Calendar")) {
        ImGui::TextDisabled("%s", app.cur_miga.empty() ? "a new database (not saved yet)"
                                                       : fs::path(app.cur_miga).filename().string().c_str());
        if (ImGui::MenuItem("New calendar database"))
            app.run_busy("Creating a new calendar database…", [&app] { app.new_database("calendar"); });
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("Just events, tasks and layers: the calendar workspace.\nSave it to a folder to name it.");
        if (ImGui::MenuItem("Open database...")) {
            if (app.on_pick_file) {
                const std::string p = app.on_pick_file("");
                if (!p.empty()) app.begin_open_database(p);
            }
        }
        if (ImGui::BeginMenu("Recent databases")) {
            const auto recent = hormiga::app_settings::load().recent;
            if (recent.empty()) ImGui::MenuItem("(none yet)", nullptr, false, false);
            for (const auto& r : recent) {
                const bool here = r == app.cur_miga;
                if (ImGui::MenuItem(fs::path(r).filename().string().c_str(), here ? "open" : nullptr, false, !here))
                    app.begin_open_database(r);
                if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", r.c_str());
            }
            ImGui::EndMenu();
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Save", "Ctrl+S")) app.save_database(!app.cur_miga.empty());
        /* SAVE TO FOLDER, as on the phone (2026-12-04): the database moves there and
         * stays itself; every Hormiga app finds it in that folder. */
        if (ImGui::MenuItem("Save to folder...")) {
            if (app.on_pick_folder) {
                const std::string dir = app.on_pick_folder();
                if (!dir.empty()) {
                    const std::string err = app.move_database_to(dir);
                    if (err.empty()) maiz::show_snackbar(d.ph.snack, "Saved in " + dir);
                    else app.toast(err, true);
                }
            }
        }
        if (ImGui::MenuItem("Save as a copy...") && app.on_save_file) {
            const std::string p = app.on_save_file(app.cur_miga.empty() ? "my-calendar.miga"
                                                                         : fs::path(app.cur_miga).filename().string());
            if (!p.empty()) app.run_busy("Saving database…", [&app, p] { app.save_database_as(p, true); });
        }
        if (ImGui::MenuItem("Databases...")) app.win_databases = true;
        ImGui::SeparatorText("Sharing");
        if (ImGui::MenuItem("Share this database...")) app.win_share = true;
        if (ImGui::MenuItem("Join a shared database...")) app.win_discover = true;
        if (ImGui::MenuItem("Profile...")) app.win_profile = true;
        ImGui::Separator();
        if (ImGui::MenuItem("Quit", "Ctrl+Q") && app.on_quit) app.on_quit();
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Edit")) {
        if (ImGui::MenuItem("Undo", "Ctrl+Z")) app.dispatch_and_reproject("undo");
        if (ImGui::MenuItem("Redo", "Ctrl+Y")) app.dispatch_and_reproject("redo");
        ImGui::Separator();
        if (ImGui::MenuItem("New event", "C")) {
            const ImGuiViewport* vp = ImGui::GetMainViewport();
            open_add(d, false, c.anchor, 9 * 60, 10 * 60, ImVec2(vp->WorkPos.x + vp->WorkSize.x * 0.4f, vp->WorkPos.y + 80));
        }
        if (ImGui::MenuItem("New task", "Shift+C")) {
            const ImGuiViewport* vp = ImGui::GetMainViewport();
            open_add(d, true, -1, -1, -1, ImVec2(vp->WorkPos.x + vp->WorkSize.x * 0.4f, vp->WorkPos.y + 80));
        }
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("View")) {
        for (const View v : tl::kViews)
            if (ImGui::MenuItem((std::string(view_icon(v)) + "  " + tl::view_label(v)).c_str(), view_key_hint(v), c.view == v))
                go(d, v, c.anchor);
        ImGui::Separator();
        if (ImGui::MenuItem("Today", "T")) go(d, c.view, hormiga::today_days());
        ImGui::Separator();
        if (ImGui::MenuItem("Sidebar", "Ctrl+B", d.sidebar)) d.sidebar = !d.sidebar, save_prefs(d);
        if (ImGui::MenuItem("Tasks beside the calendar", "Ctrl+T", d.tasks)) d.tasks = !d.tasks, save_prefs(d);
        if (ImGui::MenuItem("Finished tasks on the calendar", nullptr, c.show_done))
            c.show_done = !c.show_done, CalUi::save_prefs(c);
        if (ImGui::MenuItem("Weeks start on Monday", nullptr, c.week_start == 1))
            c.week_start = c.week_start ? 0 : 1, CalUi::save_prefs(c), d.top_for = -1;
        if (ImGui::MenuItem("24-hour clock", nullptr, app.clock24)) {
            app.clock24 = !app.clock24;
            f.out.push_back(std::string("config set ui.clock24 \"") + (app.clock24 ? "1" : "0") + "\"");
        }
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Help")) {
        if (ImGui::MenuItem("Keyboard shortcuts", "?")) d.keys_open = true;
        ImGui::EndMenu();
    }
    // who else is here (members on the LAN), then you: as Hormiga's menu bar shows them
    LanRuntime::draw_presence_strip(app);
    ImGui::EndMainMenuBar();
}

/* ── THE TOOLBAR: ≡, Today, ‹ ›, the month, Find a month, the views, Tasks ── */
void DeskCal::toolbar(HormigaApp& app, DeskCal& d, Frame& f) {
    CalUi& c = d.cal();
    const ImGuiStyle& st = ImGui::GetStyle();
    const float h = ImGui::GetFontSize() * 1.35f + st.FramePadding.y * 2.0f + 16.0f;
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10, 8));
    const bool open = ImGui::BeginViewportSideBar("##desk-tool", ImGui::GetMainViewport(), ImGuiDir_Up, h,
                                                  ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse |
                                                      ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoCollapse);
    ImGui::PopStyleVar();
    if (!open) {
        ImGui::End();
        return;
    }
    const long long today = hormiga::today_days();
    const tl::Ymd a = tl::ymd_of(c.anchor), t = tl::ymd_of(today);
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
    if (ImGui::Button(ICON_FA_BARS "##side", ImVec2(ImGui::GetFrameHeight() * 1.2f, 0))) d.sidebar = !d.sidebar, save_prefs(d);
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("The sidebar (Ctrl+B)");
    ImGui::PopStyleColor();
    ImGui::SameLine();
    {   // the app's mark
        const float s = ImGui::GetFrameHeight();
        const ImVec2 q = ImGui::GetCursorScreenPos();
        ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(q.x + s * 0.18f, q.y + s * 0.18f),
                                                  ImVec2(q.x + s * 0.82f, q.y + s * 0.82f),
                                                  ImGui::GetColorU32(ImGuiCol_CheckMark), s * 0.12f);
        ImGui::Dummy(ImVec2(s, s));
        ImGui::SameLine();
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted("Calendar");
    }
    ImGui::SameLine(0, 24);
    if (ImGui::Button("Today")) go(d, c.view, today);
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s  (T)", tl::span_label({today, today}).c_str());
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
    int step = 0;
    if (ImGui::Button(ICON_FA_CHEVRON_LEFT "##prev")) step = -1;
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Earlier  (K or Left)");
    ImGui::SameLine(0, 2);
    if (ImGui::Button(ICON_FA_CHEVRON_RIGHT "##next")) step = 1;
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Later  (J or Right)");
    ImGui::PopStyleColor();
    if (step) {
        if (c.view == View::Month) go(d, View::Month, tl::day_of(tl::add_months({a.y, a.m, 1}, step)));
        else if (c.view == View::Year) {
            if (!c.year_from) c.year_from = a.y, c.year_to = a.y + 2; // as the Year view starts
            c.year_from += step, c.year_to += step;
        } else if (c.view == View::Schedule) c.anchor += step * 30;
        else c.anchor = tl::view_step(c.view, c.anchor, step), c.hours_scrolled = true;
    }
    ImGui::SameLine(0, 14);

    // the title: the month (the year in Year), the range in 3 days and Week
    std::string title;
    if (c.view == View::Year) {
        title = c.year_from && c.year_to > c.year_from ? std::to_string(c.year_from) + " \xe2\x80\x93 " + std::to_string(c.year_to)
                                                       : std::to_string(a.y);
    } else if (c.view == View::Week || c.view == View::ThreeDay) {
        const int n = tl::view_days(c.view);
        const long long first = tl::view_first(c.view, c.anchor, c.week_start);
        const tl::Ymd x = tl::ymd_of(first), y = tl::ymd_of(first + n - 1);
        title = x.m == y.m ? std::string(tl::month_name(x.m)) + " " + std::to_string(x.y)
                           : std::string(tl::month_short(x.m)) + (x.y != y.y ? " " + std::to_string(x.y) : "") +
                                 " \xe2\x80\x93 " + tl::month_short(y.m) + " " + std::to_string(y.y);
    } else if (c.view == View::Day) {
        title = std::string(tl::weekday_short(tl::weekday(c.anchor))) + " " + std::to_string(a.d) + " " +
                tl::month_name(a.m) + (a.y != t.y ? " " + std::to_string(a.y) : "");
    } else {
        title = std::string(tl::month_name(a.m)) + " " + std::to_string(a.y);
    }
    ImGui::PushFont(nullptr, ImGui::GetFontSize() * 1.3f);
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(title.c_str());
    ImGui::PopFont();

    // the right-hand group: Find a month, the views, Tasks
    const char* tasks_label = d.tasks ? ICON_FA_LIST_CHECK "  Tasks" : ICON_FA_LIST_CHECK "  Tasks##off";
    const float views_w = 6 * 74.0f;
    const float tasks_w = ImGui::CalcTextSize(ICON_FA_LIST_CHECK "  Tasks").x + st.FramePadding.x * 2;
    const float find_w = 230.0f;
    const float right_x = ImGui::GetWindowContentRegionMax().x;
    const float want = find_w + views_w + tasks_w + st.ItemSpacing.x * 3;
    ImGui::SameLine(std::max(ImGui::GetCursorPosX() + 16.0f, right_x - want));
    ImGui::SetNextItemWidth(find_w);
    if (d.find_focus) {
        ImGui::SetKeyboardFocusHere();
        d.find_focus = false;
    }
    const bool enter = ImGui::InputTextWithHint("##find", ICON_FA_MAGNIFYING_GLASS "  Find a month  (/)", d.find,
                                                sizeof d.find, ImGuiInputTextFlags_EnterReturnsTrue);
    const ImVec2 under(ImGui::GetItemRectMin().x, ImGui::GetItemRectMax().y + 4.0f);
    if (ImGui::IsItemActive() || d.find[0]) d.find_open = true;
    if (ImGui::IsItemActive() && ImGui::IsKeyPressed(ImGuiKey_Escape)) d.find[0] = 0, d.find_open = false;
    if (enter) {
        const auto hits = tl::find_months(d.find, t.y, t.m);
        if (!hits.empty()) {
            const auto& hit = hits.front();
            go(d, hit.year_only ? View::Year : View::Month,
               hormiga::days_from_civil(hit.y, hit.m, hit.y == t.y && hit.m == t.m ? t.d : 1));
            d.find[0] = 0;
            d.find_open = false;
        }
    }
    ImGui::SameLine();
    {
        static const View order[] = {View::Day, View::ThreeDay, View::Week, View::Month, View::Year, View::Schedule};
        int cur = 3;
        for (int i = 0; i < 6; ++i)
            if (order[i] == c.view) cur = i;
        const int was = cur;
        if (maiz::segmented("##views", {"Day", "3 days", "Week", "Month", "Year", "Schedule"}, cur, views_w) && cur != was)
            go(d, order[cur], c.view == View::Month && order[cur] == View::Schedule ? std::max(c.anchor, today) : c.anchor);
    }
    ImGui::SameLine();
    if (d.tasks) ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
    if (ImGui::Button(tasks_label)) {
        // with a page open, Tasks comes back to the front: the pages are closed, as the phone's Back would
        if (f.stack->can_pop()) f.stack->reset(), d.tasks = true;
        else d.tasks = !d.tasks;
        save_prefs(d);
    }
    if (d.tasks) ImGui::PopStyleColor();
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Tasks, beside the calendar  (Ctrl+T)");

    // the bar's lower edge
    const ImVec2 wp = ImGui::GetWindowPos(), ws = ImGui::GetWindowSize();
    ImGui::GetWindowDrawList()->AddLine(ImVec2(wp.x, wp.y + ws.y - 1), ImVec2(wp.x + ws.x, wp.y + ws.y - 1),
                                        ImGui::GetColorU32(ImGuiCol_Border));
    ImGui::End();
    if (d.find_open) find_results(app, d, under);
}

/* What the find box found: the months it reads as, then entries whose title
 * holds the words, as the phone's (calapp.cpp find_results), under the box. */
void DeskCal::find_results(HormigaApp& app, DeskCal& d, ImVec2 under) {
    const tl::Ymd t = tl::ymd_of(hormiga::today_days());
    const auto hits = tl::find_months(d.find, t.y, t.m);
    static std::string asked;
    static unsigned asked_gen = ~0u;
    static std::vector<std::string> found;
    if (asked != d.find || asked_gen != app.model_gen) {
        asked = d.find;
        asked_gen = app.model_gen;
        found.clear();
        const std::string q = tl::lowered(d.find);
        if (q.size() >= 2)
            for (const auto& n : app.scene.nodes) {
                if (found.size() >= 10) break;
                if (n.glyph != "event" && n.glyph != "task" && n.glyph != "incident") continue;
                if (hormiga::temper::field_value(n, "date").empty()) continue;
                if (tl::lowered(title_of(n)).find(q) != std::string::npos) found.push_back(n.name);
            }
    }
    if (!d.find[0]) {
        if (!ImGui::IsAnyItemActive()) d.find_open = false;
        return;
    }
    ImGui::SetNextWindowPos(under);
    ImGui::SetNextWindowSizeConstraints(ImVec2(300, 0), ImVec2(460, 420));
    ImGui::Begin("##desk-find", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                     ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoFocusOnAppearing);
    auto close = [&] { d.find[0] = 0, d.find_open = false; };
    for (const auto& h : hits) {
        const std::string label = h.year_only ? ICON_FA_TIMELINE "  " + std::to_string(h.y) + " (the year)"
                                              : std::string(ICON_FA_TABLE_CELLS "  ") + tl::month_name(h.m) + " " + std::to_string(h.y);
        if (ImGui::Selectable(label.c_str())) {
            go(d, h.year_only ? View::Year : View::Month, hormiga::days_from_civil(h.y, h.m, h.y == t.y && h.m == t.m ? t.d : 1));
            close();
        }
    }
    if (!found.empty()) ImGui::SeparatorText("Entries");
    for (const auto& name : found) {
        const maiz::SceneNode* n = app.scene.find(name);
        long long day = 0;
        if (!n || !hormiga::tasks::day_of(*n, day)) continue;
        ImGui::PushID(name.c_str());
        if (ImGui::Selectable((std::string(ICON_FA_CALENDAR_DAY "  ") + title_of(*n) + "   " + tl::span_label({day, day})).c_str())) {
            go(d, View::Day, day);
            d.ph.stacks[kCalendar].push("detail:" + name);
            close();
        }
        ImGui::PopID();
    }
    if (hits.empty() && found.empty())
        ImGui::TextDisabled("Type a month (\"march\", \"mar 2027\"), a year, or \"next month\".");
    ImGui::End();
}

/* ── THE SIDEBAR: + Create, a small month, the views, the layers, the rest ── */
void DeskCal::sidebar_panel(HormigaApp& app, DeskCal& d, Frame& f, ImVec2 p, ImVec2 s) {
    CalUi& c = d.cal();
    ImGui::SetNextWindowPos(p);
    ImGui::SetNextWindowSize(s);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12, 12));
    ImGui::Begin("##desk-side", nullptr, kPane);
    ImGui::PopStyleVar(2);
    CalUi::pin_sideways();

    // + Create: an event, or a task
    ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_CheckMark));
    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32_WHITE);
    const float cw = ImGui::GetContentRegionAvail().x;
    if (ImGui::Button(ICON_FA_PLUS "  Create", ImVec2(cw * 0.62f, ImGui::GetFrameHeight() * 1.25f)))
        ImGui::OpenPopup("##create");
    ImGui::PopStyleColor(2);
    const ImVec2 under(ImGui::GetItemRectMin().x, ImGui::GetItemRectMax().y);
    if (ImGui::BeginPopup("##create")) {
        const long long today = hormiga::today_days();
        long long day = c.anchor;
        if ((c.view == View::Month || c.view == View::Year || c.view == View::Schedule) &&
            tl::ymd_of(c.anchor).m == tl::ymd_of(today).m && tl::ymd_of(c.anchor).y == tl::ymd_of(today).y)
            day = today;
        const int h = std::atoi(hormiga::local_stamp().c_str() + 11);
        const int t0 = day == today ? std::min(23, h + 1) * 60 : 9 * 60;
        if (ImGui::Selectable(ICON_FA_CALENDAR_DAY "  Event", false, 0, ImVec2(180, 0)))
            open_add(d, false, day, t0, std::min(t0 + 60, 24 * 60), ImVec2(under.x + 8, under.y + 8));
        if (ImGui::Selectable(ICON_FA_SQUARE_CHECK "  Task"))
            open_add(d, true, -1, -1, -1, ImVec2(under.x + 8, under.y + 8));
        ImGui::EndPopup();
    }
    ImGui::Spacing();
    mini_month(app, d);

    ImGui::SeparatorText("Views");
    for (const View v : tl::kViews) {
        const bool on = c.view == v;
        if (ImGui::Selectable((std::string(view_icon(v)) + "    " + tl::view_label(v)).c_str(), on))
            go(d, v, v == View::Schedule && c.view == View::Month ? std::max(c.anchor, hormiga::today_days()) : c.anchor);
        ImGui::SameLine(ImGui::GetContentRegionMax().x - ImGui::CalcTextSize("W").x - 4);
        ImGui::TextDisabled("%s", view_key_hint(v));
    }
    layer_rows(app, d, f);

    ImGui::SeparatorText("");
    auto row = [&](const char* label, bool on) { return ImGui::Selectable(label, on); };
    const std::string top = f.stack->top();
    if (row(ICON_FA_LIST_CHECK "    Tasks", d.tasks && !f.stack->can_pop())) {
        f.stack->reset();
        d.tasks = true;
        save_prefs(d);
    }
    const std::size_t binned = hormiga::trash::receipts(app.scene).size();
    if (row((std::string(ICON_FA_TRASH_CAN "    Trash") + (binned ? "  (" + std::to_string(binned) + ")" : "")).c_str(),
            top == "trash")) {
        f.stack->reset();
        f.stack->push("trash");
    }
    if (row(ICON_FA_GEAR "    Settings", top == "settings")) {
        f.stack->reset();
        f.stack->push("settings");
    }
    if (row(ICON_FA_USERS "    Sharing", app.win_share)) app.win_share = true;
    if (row(ICON_FA_DATABASE "    Databases", app.win_databases)) app.win_databases = true;
    if (row(ICON_FA_USER "    Profile", app.win_profile)) app.win_profile = true;

    // the database this is, at the foot
    ImGui::Spacing();
    ImGui::PushTextWrapPos(0.0f);
    ImGui::TextDisabled("%s %s", ICON_FA_FILE,
                        app.cur_miga.empty() ? "not saved to a file yet" : fs::path(app.cur_miga).filename().string().c_str());
    ImGui::PopTextWrapPos();
    if (ImGui::IsItemHovered() && !app.cur_miga.empty()) ImGui::SetTooltip("%s", app.cur_miga.c_str());

    // its right edge: drag to widen
    if (splitter("##side-split", ImVec2(p.x + s.x - 4.0f, p.y), s.y, d.side_w, 1.0f, 180.0f, 420.0f)) save_prefs(d);
    ImGui::End();
}

/* A SMALL MONTH, to go anywhere in two clicks: the days of the view lit, today
 * on a disc; a day clicked opens it in the view you are in (Month and Year: its
 * Day). ‹ › page it without moving the calendar. */
void DeskCal::mini_month(HormigaApp& app, DeskCal& d) {
    (void)app;
    CalUi& c = d.cal();
    const long long today = hormiga::today_days();
    if (d.mini_for != c.anchor) { // it follows the calendar until paged
        d.mini_for = c.anchor;
        const tl::Ymd a = tl::ymd_of(c.anchor);
        d.mini = hormiga::days_from_civil(a.y, a.m, 1);
    }
    const tl::Ymd m = tl::ymd_of(d.mini);
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted((std::string(tl::month_name(m.m)) + " " + std::to_string(m.y)).c_str());
    const float bw = ImGui::GetFrameHeight();
    ImGui::SameLine(ImGui::GetContentRegionMax().x - bw * 2 - 4);
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
    if (ImGui::Button(ICON_FA_ANGLE_LEFT "##mprev", ImVec2(bw, 0))) d.mini = tl::day_of(tl::add_months({m.y, m.m, 1}, -1));
    ImGui::SameLine(0, 4);
    if (ImGui::Button(ICON_FA_ANGLE_RIGHT "##mnext", ImVec2(bw, 0))) d.mini = tl::day_of(tl::add_months({m.y, m.m, 1}, 1));
    ImGui::PopStyleColor();

    const float W = ImGui::GetContentRegionAvail().x, cw = W / 7.0f, ch = ImGui::GetFontSize() * 1.55f;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 p = ImGui::GetCursorScreenPos();
    for (int i = 0; i < 7; ++i) {
        const char* l = tl::weekday_letter(c.week_start + i);
        const ImVec2 ls = ImGui::CalcTextSize(l);
        dl->AddText(ImVec2(p.x + cw * (i + 0.5f) - ls.x * 0.5f, p.y), ImGui::GetColorU32(ImGuiCol_TextDisabled), l);
    }
    const long long first = tl::month_first_cell(m.y, m.m, c.week_start);
    // the days the view shows
    long long v0 = c.anchor, v1 = c.anchor;
    if (const int n = tl::view_days(c.view); n > 0) v0 = tl::view_first(c.view, c.anchor, c.week_start), v1 = v0 + n - 1;
    const float top = p.y + ch;
    const ImU32 acc = ImGui::GetColorU32(ImGuiCol_CheckMark);
    for (int r = 0; r < 6; ++r)
        for (int i = 0; i < 7; ++i) {
            const long long day = first + 7LL * r + i;
            const tl::Ymd y = tl::ymd_of(day);
            const ImVec2 q(p.x + cw * i, top + ch * r);
            ImGui::SetCursorScreenPos(q);
            ImGui::PushID((int)(day & 0x7fffffff));
            if (ImGui::InvisibleButton("##md", ImVec2(cw, ch))) {
                const View v = c.view == View::Month || c.view == View::Year || c.view == View::Schedule ? View::Day : c.view;
                go(d, v, day);
            }
            const bool hov = ImGui::IsItemHovered();
            ImGui::PopID();
            const ImVec2 cc(q.x + cw * 0.5f, q.y + ch * 0.5f);
            const bool in_view = tl::view_days(c.view) > 0 && day >= v0 && day <= v1;
            if (in_view) dl->AddRectFilled(ImVec2(q.x, q.y + 1), ImVec2(q.x + cw, q.y + ch - 1), (acc & 0x00ffffffu) | 0x30000000u);
            if (day == today) dl->AddCircleFilled(cc, ch * 0.42f, acc);
            else if (hov) dl->AddCircleFilled(cc, ch * 0.42f, ImGui::GetColorU32(ImGuiCol_FrameBgHovered));
            const std::string n = std::to_string(y.d);
            const ImVec2 ns = ImGui::CalcTextSize(n.c_str());
            dl->AddText(ImVec2(cc.x - ns.x * 0.5f, cc.y - ns.y * 0.5f),
                        day == today ? IM_COL32_WHITE
                        : y.m != m.m ? ImGui::GetColorU32(ImGuiCol_TextDisabled)
                                     : ImGui::GetColorU32(ImGuiCol_Text),
                        n.c_str());
        }
    ImGui::SetCursorScreenPos(ImVec2(p.x, top + ch * 6 + 2));
    ImGui::Dummy(ImVec2(W, 0));
}

/* THE LAYERS, as the phone's drawer has them (calapp_layers.cpp): each row an
 * eye (shown here or not), its name (click: new things go on it, a tick says
 * so) and a pencil (its page, in the panel); Everything else; New layer. What
 * is hidden and what is selected are this computer's, as the phone's are its. */
void DeskCal::layer_rows(HormigaApp& app, DeskCal& d, Frame& f) {
    CalUi& c = d.cal();
    ImGui::SeparatorText("Layers");
    const auto ls = CalUi::layers(app, c);
    const float rh = ImGui::GetFrameHeight(), eye_w = rh, pen_w = rh;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    auto eye = [&](const char* id, bool shown, ImU32 col) {
        const ImVec2 q = ImGui::GetCursorScreenPos();
        const bool hit = ImGui::InvisibleButton(id, ImVec2(eye_w, rh));
        if (ImGui::IsItemHovered()) ImGui::SetTooltip(shown ? "Shown: click to hide" : "Hidden: click to show");
        // a box in the layer's colour, filled when shown (a desktop calendar's checkbox)
        const float b = rh * 0.5f;
        const ImVec2 b0(q.x + (eye_w - b) * 0.5f, q.y + (rh - b) * 0.5f), b1(b0.x + b, b0.y + b);
        if (shown) {
            dl->AddRectFilled(b0, b1, col, 3.0f);
            const ImVec2 ts = ImGui::CalcTextSize(ICON_FA_CHECK);
            ImGui::PushFont(nullptr, ImGui::GetFontSize() * 0.7f);
            const ImVec2 ts2 = ImGui::CalcTextSize(ICON_FA_CHECK);
            dl->AddText(ImVec2(b0.x + (b - ts2.x) * 0.5f, b0.y + (b - ts2.y) * 0.5f), IM_COL32_WHITE, ICON_FA_CHECK);
            ImGui::PopFont();
            (void)ts;
        } else {
            dl->AddRect(b0, b1, col, 3.0f, 0, 1.6f);
        }
        return hit;
    };
    for (const Layer& L : ls) {
        ImGui::PushID(L.name.c_str());
        const float W = ImGui::GetContentRegionAvail().x;
        if (eye("##eye", L.shown, L.col)) {
            if (L.shown) c.hidden.insert(L.name);
            else c.hidden.erase(L.name);
            CalUi::save_prefs(c);
        }
        ImGui::SameLine(0, 0);
        const ImVec2 n0 = ImGui::GetCursorScreenPos();
        const float nw = std::max(40.0f, W - eye_w - pen_w);
        if (ImGui::InvisibleButton("##into", ImVec2(nw, rh))) {
            if (L.into) c.into.erase(L.name);
            else c.into.insert(L.name);
            CalUi::save_prefs(c);
        }
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip(L.into ? "New things go on %s: click to stop" : "Click: new things go on %s", L.title.c_str());
        if (L.into) dl->AddRectFilled(n0, ImVec2(n0.x + nw, n0.y + rh), (L.col & 0x00ffffffu) | 0x38000000u, 4.0f);
        else if (ImGui::IsItemHovered()) dl->AddRectFilled(n0, ImVec2(n0.x + nw, n0.y + rh), ImGui::GetColorU32(ImGuiCol_HeaderHovered), 4.0f);
        dl->PushClipRect(n0, ImVec2(n0.x + nw - 4.0f, n0.y + rh), true);
        const float ty = n0.y + (rh - ImGui::GetFontSize()) * 0.5f;
        dl->AddText(ImVec2(n0.x + 6.0f, ty), ImGui::GetColorU32(L.shown ? ImGuiCol_Text : ImGuiCol_TextDisabled), L.title.c_str());
        if (L.into) {
            const ImVec2 ts = ImGui::CalcTextSize(ICON_FA_CHECK);
            dl->AddText(ImVec2(n0.x + nw - ts.x - 8.0f, ty), L.col, ICON_FA_CHECK);
        }
        dl->PopClipRect();
        ImGui::SameLine(0, 0);
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
        if (ImGui::Button(ICON_FA_PEN "##edit", ImVec2(pen_w, rh))) {
            f.stack->reset();
            f.stack->push("layer:" + L.name);
            c.layer_title[0] = 0; // the page fills it
        }
        ImGui::PopStyleColor();
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Its name, colour and the tags it gives");
        ImGui::PopID();
    }
    {
        const bool shown = !c.hidden.count("");
        if (eye("##eye-rest", shown, ImGui::GetColorU32(ImGuiCol_TextDisabled))) {
            if (shown) c.hidden.insert("");
            else c.hidden.erase("");
            CalUi::save_prefs(c);
        }
        ImGui::SameLine(0, 0);
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled(" %s", ls.empty() ? "Everything" : "Everything else");
    }
    if (ImGui::Selectable(ICON_FA_PLUS "    New layer")) {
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
            f.stack->reset();
            f.stack->push("layer:" + name);
            c.layer_title[0] = 0;
        }
    }
}

/* ── THE PANEL ON THE RIGHT ──────────────────────────────────────────────────
 * The phone's pages, as they are, in a column beside the calendar: an entry's
 * page (detail:), a layer's (layer:), Evolve (evolve:), the Trash, the
 * Calendar's settings. With none open, Tasks is here. A page has a head: Back
 * (to the page under it, or to Tasks) and Close. */
void DeskCal::right_panel(HormigaApp& app, DeskCal& d, Frame& f, ImVec2 p, ImVec2 s) {
    PhoneUi& ph = d.ph;
    CalUi& c = d.cal();
    ImGui::SetNextWindowPos(p);
    ImGui::SetNextWindowSize(s);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14, 12));
    ImGui::Begin("##desk-panel", nullptr, kPane);
    ImGui::PopStyleVar(2);
    const std::string route = f.stack->top();
    if (!f.stack->can_pop()) {
        tasks_pane(app, d, f);
    } else {
        // the head
        const bool is_detail = route.rfind("detail:", 0) == 0;
        const maiz::SceneNode* n = is_detail ? app.scene.find(route.substr(7)) : nullptr;
        std::string title = is_detail                          ? (n ? (n->glyph == "task" ? "Task" : n->glyph == "event" ? "Event" : kind_label(n->glyph)) : std::string("Removed"))
                            : route.rfind("layer:", 0) == 0    ? std::string("Layer")
                            : route.rfind("evolve:", 0) == 0   ? std::string("Evolve")
                            : route == "trash"                 ? std::string("Trash")
                            : route == "settings"              ? std::string("Calendar settings")
                            : route == "more"                  ? std::string("All settings")
                                                               : std::string();
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
        if (ImGui::Button(ICON_FA_ARROW_LEFT "##back")) f.stack->pop();
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Back  (Esc)");
        ImGui::SameLine();
        ImGui::AlignTextToFramePadding();
        ImGui::PushFont(nullptr, ImGui::GetFontSize() * 1.1f);
        ImGui::TextUnformatted(title.c_str());
        ImGui::PopFont();
        ImGui::SameLine(ImGui::GetContentRegionMax().x - ImGui::GetFrameHeight());
        if (ImGui::Button(ICON_FA_XMARK "##close", ImVec2(ImGui::GetFrameHeight(), 0))) f.stack->reset();
        if (ImGui::IsItemHovered()) ImGui::SetTooltip(d.tasks ? "Close: back to Tasks" : "Close");
        ImGui::PopStyleColor();
        ImGui::Separator();
        // the page, scrolled on its own
        ImGui::BeginChild("##page", ImVec2(0, 0), ImGuiChildFlags_None);
        CalUi::pin_sideways();
        Frame pf;
        pf.stack = f.stack;
        pf.route = route;
        if (is_detail) {
            if (n) CalUi::entry_page(app, ph, c, pf, *n);
            else {
                maiz::dim_wrapped("This was removed, here or on another device.");
                if (ImGui::Button("Back")) f.stack->pop();
            }
        } else if (route.rfind("layer:", 0) == 0) {
            CalUi::layer_page(app, ph, c, pf, route.substr(6));
        } else if (route.rfind("evolve:", 0) == 0) {
            if (const maiz::SceneNode* e = app.scene.find(route.substr(7))) CalUi::evolve_page(app, ph, c, pf, *e);
            else maiz::dim_wrapped("This was removed, here or on another device.");
        } else if (route == "trash") {
            CalUi::trash_page(app, ph, c, pf);
        } else if (route == "settings") {
            CalUi::settings_page(app, ph, c, pf);
        } else if (route == "more") {
            PhoneUi::settings(app, ph, pf);
        }
        for (auto& cmd : pf.out) f.out.push_back(std::move(cmd));
        ImGui::EndChild();
    }
    if (splitter("##panel-split", ImVec2(p.x, p.y), s.y, d.panel_w, -1.0f, 300.0f, 640.0f)) save_prefs(d);
    ImGui::End();
}

bool DeskCal::splitter(const char* id, ImVec2 p, float h, float& w, float dir, float lo, float hi) {
    const ImVec2 back = ImGui::GetCursorScreenPos();
    ImGui::SetCursorScreenPos(p);
    ImGui::InvisibleButton(id, ImVec2(5.0f, h));
    bool released = false;
    if (ImGui::IsItemHovered() || ImGui::IsItemActive()) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
    if (ImGui::IsItemActive()) w = std::clamp(w + ImGui::GetIO().MouseDelta.x * dir, lo, hi);
    if (ImGui::IsItemDeactivated()) released = true;
    if (ImGui::IsItemHovered() || ImGui::IsItemActive())
        ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(p.x + 1, p.y), ImVec2(p.x + 4, p.y + h),
                                                  ImGui::GetColorU32(ImGuiCol_SeparatorHovered));
    ImGui::SetCursorScreenPos(back);
    ImGui::Dummy(ImVec2(0, 0)); // the cursor moved back: an item there, or ImGui says the window grew by it
    return released;
}

/* ── THE KEYBOARD ────────────────────────────────────────────────────────────
 * Google Calendar's keys, a layout people already know (the phone's brief
 * copied its arrangement, never its look): T today, D / X / W / M / Y / A the
 * views, J K and the arrows step, C a new event, Shift+C a new task, / finds a
 * month, Esc closes what is on top, Delete sends the open entry to the trash.
 * Never while typing. */
void DeskCal::keyboard(HormigaApp& app, DeskCal& d, Frame& f) {
    CalUi& c = d.cal();
    const ImGuiIO& io = ImGui::GetIO();
    // the application's own, as Hormiga's are (app.cpp)
    if (io.KeyCtrl && !io.WantTextInput) {
        if (ImGui::IsKeyPressed(ImGuiKey_Z, false)) app.dispatch_and_reproject(io.KeyShift ? "redo" : "undo");
        else if (ImGui::IsKeyPressed(ImGuiKey_Y, false)) app.dispatch_and_reproject("redo");
        else if (ImGui::IsKeyPressed(ImGuiKey_S, false)) app.save_database(!app.cur_miga.empty());
        else if (ImGui::IsKeyPressed(ImGuiKey_B, false)) d.sidebar = !d.sidebar, save_prefs(d);
        else if (ImGui::IsKeyPressed(ImGuiKey_T, false)) d.tasks = !d.tasks, save_prefs(d);
        else if (ImGui::IsKeyPressed(ImGuiKey_F, false)) d.find_focus = true;
        else if (ImGui::IsKeyPressed(ImGuiKey_Q, false) && app.on_quit) app.on_quit();
        return;
    }
    if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
        if (c.add.open) c.add.open = false;
        else if (d.keys_open) d.keys_open = false;
        else if (d.find_open) d.find[0] = 0, d.find_open = false;
        else if (!io.WantTextInput && f.stack->can_pop()) f.stack->pop();
        return;
    }
    if (io.WantTextInput || c.add.open || io.KeyAlt) return;
    const long long today = hormiga::today_days();
    auto key = [](ImGuiKey k) { return ImGui::IsKeyPressed(k, false); };
    if (key(ImGuiKey_T)) go(d, c.view, today);
    else if (key(ImGuiKey_D)) go(d, View::Day, c.anchor);
    else if (key(ImGuiKey_X)) go(d, View::ThreeDay, c.anchor);
    else if (key(ImGuiKey_W)) go(d, View::Week, c.anchor);
    else if (key(ImGuiKey_M)) go(d, View::Month, c.anchor);
    else if (key(ImGuiKey_Y)) go(d, View::Year, c.anchor);
    else if (key(ImGuiKey_A)) go(d, View::Schedule, std::max(c.anchor, today));
    else if (key(ImGuiKey_Slash) && io.KeyShift) d.keys_open = !d.keys_open;
    else if (key(ImGuiKey_Slash)) d.find_focus = true;
    else if (key(ImGuiKey_C)) {
        const ImGuiViewport* vp = ImGui::GetMainViewport();
        const ImVec2 at(vp->WorkPos.x + vp->WorkSize.x * 0.4f, vp->WorkPos.y + 60);
        if (io.KeyShift) open_add(d, true, -1, -1, -1, at);
        else {
            const int h = std::atoi(hormiga::local_stamp().c_str() + 11);
            const long long day = tl::view_days(c.view) > 0 ? c.anchor : (c.anchor == today ? today : c.anchor);
            const int t0 = day == today ? std::min(23, h + 1) * 60 : 9 * 60;
            open_add(d, false, day, t0, std::min(t0 + 60, 24 * 60), at);
        }
    } else if (key(ImGuiKey_Delete) || key(ImGuiKey_Backspace)) {
        if (!d.selected.empty())
            if (const maiz::SceneNode* n = app.scene.find(d.selected)) {
                CalUi::to_trash(app, d.ph, f, *n);
                f.stack->pop();
            }
    } else {
        int step = 0;
        if (key(ImGuiKey_J) || key(ImGuiKey_N) || key(ImGuiKey_RightArrow)) step = 1;
        if (key(ImGuiKey_K) || key(ImGuiKey_P) || key(ImGuiKey_LeftArrow)) step = -1;
        if (step) {
            const tl::Ymd a = tl::ymd_of(c.anchor);
            if (c.view == View::Month) go(d, View::Month, tl::day_of(tl::add_months({a.y, a.m, 1}, step)));
            else if (c.view == View::Year) {
                if (!c.year_from) c.year_from = a.y, c.year_to = a.y + 2;
                c.year_from += step, c.year_to += step;
            }
            else if (c.view == View::Schedule) c.anchor += step * 30;
            else c.anchor = tl::view_step(c.view, c.anchor, step), c.hours_scrolled = true;
        }
    }
}

void DeskCal::shortcuts_window(DeskCal& d) {
    if (!d.keys_open) return;
    ImGui::SetNextWindowSize(ImVec2(380, 0), ImGuiCond_Appearing);
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    if (ImGui::Begin(ICON_FA_KEYBOARD "  Keyboard shortcuts", &d.keys_open,
                     ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_AlwaysAutoResize)) {
        static const char* rows[][2] = {
            {"T", "Today"},           {"D  X  W  M  Y  A", "Day, 3 days, Week, Month, Year, Schedule"},
            {"J  K  or  \xe2\x86\x92  \xe2\x86\x90", "Later, earlier"},
            {"C", "A new event"},     {"Shift+C", "A new task"},
            {"/  or  Ctrl+F", "Find a month"},
            {"Esc", "Close what is on top"},
            {"Delete", "The open entry to the trash"},
            {"Ctrl+Z  Ctrl+Y", "Undo, redo"},
            {"Ctrl+S", "Save into the .miga"},
            {"Ctrl+B  Ctrl+T", "The sidebar, Tasks"},
            {"?", "This list"}};
        if (ImGui::BeginTable("##keys", 2, ImGuiTableFlags_SizingFixedFit)) {
            for (const auto& r : rows) {
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::TextDisabled("%s", r[0]);
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(r[1]);
            }
            ImGui::EndTable();
        }
        ImGui::Spacing();
        maiz::dim_wrapped("With the mouse: drag on empty hours to draw an event; drag an event to move it, its lower "
                          "edge to stretch it; drag across days in Month for a span; drag a task from Tasks onto a "
                          "day or an hour to plan it. Right-click a task for more.");
    }
    ImGui::End();
}
