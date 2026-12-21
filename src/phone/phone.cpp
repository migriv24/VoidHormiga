/* phone/phone.cpp — Hormiga on a phone: a navigation bar and eight screens over
 * the same core, the same sync and the same commands as the desktop.
 *
 * The author's scope (2026-09-23), which is the brief for this front-end:
 *   no Builder, no Map, no visible console, no windows at all; screens under
 *   a navigation bar; the DATA screen is the thing tested across networked
 *   devices, and the CALENDAR gets a phone-shaped overhaul.
 * And (2026-09-25): the bar is the person's to arrange, from Data, Calendar,
 * Notes, the network, Profile, Settings and the Antfarm, around ONE locked
 * centre button, the Hormiga button, which opens a gallery of everything.
 * See okf/concepts/sections/mobile.md for the reasoning.
 *
 * WHAT IS SHARED WITH THE DESKTOP, deliberately, because the author's other
 * instruction was that interactions stay consistent across devices:
 *   - every edit is the same dispatcher command (`set`, `tag`, `rm`, `undo`),
 *     through the same `dispatch_and_reproject`, so a phone edit replays;
 *   - presence declares the SAME surface ids the desktop does (`table:data`,
 *     `calendar`, `list:notes`), so a desktop member sees "in Data" whichever
 *     device you are on, and your selection is the rune on your screen;
 *   - the join flow and the profile are the desktop's own bodies
 *     (LanRuntime::draw_discover_body, draw_profile_body), not copies.
 *
 * WHAT IS NOT: layout. `phone/` may not include `ui/` (tools/check_layering.py);
 * it calls HormigaApp's methods through app.hpp and draws its own screens,
 * which live in phone_data.cpp, phone_more.cpp, phone_migos.cpp and
 * phone_migas.cpp. This file is the frame: the bars, the gallery, which screen.
 *
 * RUN IT on a desktop with `voidhormiga --phone <database>`: a phone-sized
 * window, the mouse as a finger. `--touch` adds the drawn keyboard.
 */
#include "phone/phone_ui.hpp"
#include "app/plaza_live.hpp" // is the square on: then it is a canvas

#include "domain/date_query.hpp" // today_days
#include "voidmaiz/location.hpp"   // the map's "where am I", stopped off the map

#include <cctype>
#include <cfloat>
#include <filesystem>

namespace hormiga::phone {

namespace {

const ScreenInfo kInfo[kScreens] = {
    {"data", ICON_FA_ADDRESS_BOOK, "Data", "People, organizations and events, as cards"},
    {"calendar", ICON_FA_CALENDAR_DAYS, "Calendar", "The week, the day, and what is coming"},
    {"map", ICON_FA_MAP_LOCATION_DOT, "Map", "Where things are: places, pins, notes, and you"},
    {"notes", ICON_FA_NOTE_STICKY, "Notes", "Notes, shared with the database or kept private"},
    {"migos", ICON_FA_USERS, "Migos", "Your network: who is here, transfers, joining, sharing"},
    {"migas", ICON_FA_DATABASE, "Migas", "The databases on this phone: open, new, import, export"},
    {"profile", ICON_FA_USER, "Profile", "Who you are to the people you share with"},
    {"settings", ICON_FA_GEAR, "Settings", "This app on this phone: files, problems, and Advanced"},
    {"antfarm", ICON_FA_DIAGRAM_PROJECT, "Antfarm", "The database's machinery: backends and devices"},
    {"tasks", ICON_FA_SQUARE_CHECK, "Tasks", "What to do: overdue, today, coming up and someday"},
    {"plaza", ICON_FA_PEOPLE_GROUP, "Plaza", "Who is around you, and the tags you give them"},
    {"pagina", ICON_FA_FILE_LINES, "Pagina", "Documents: meeting notes, research, anything written"},
};

} // namespace

const ScreenInfo& screen_info(int s) { return kInfo[s >= 0 && s < kScreens ? s : 0]; }

int screen_by_key(const std::string& key) {
    for (int i = 0; i < kScreens; ++i)
        if (key == kInfo[i].key) return i;
    return -1;
}

/* ── WHICH APPLICATION THIS FRONT-END IS (2026-11-30) ────────────────────────
 * Calendar, Maps and Notes are Hormiga's front-end split into dedicated
 * sibling apps over the same core, sync and .miga. See phone/flavor.hpp. */
const char* flavor_key(Flavor f) {
    switch (f) {
    case Flavor::Calendar: return "calendar";
    case Flavor::Maps: return "maps";
    case Flavor::Notes: return "notes";
    case Flavor::Plaza: return "plaza";
    case Flavor::Pagina: return "pagina";
    default: return "full";
    }
}

const char* flavor_name(Flavor f) {
    switch (f) {
    case Flavor::Calendar: return "Calendar";
    case Flavor::Maps: return "Maps";
    case Flavor::Notes: return "Notes";
    case Flavor::Plaza: return "Plaza";
    case Flavor::Pagina: return "Pagina";
    default: return "Hormiga";
    }
}

const char* flavor_full_name(Flavor f) {
    switch (f) {
    case Flavor::Calendar: return "Hormiga Calendar";
    case Flavor::Maps: return "Hormiga Maps";
    case Flavor::Notes: return "Hormiga Notes";
    case Flavor::Plaza: return "Hormiga Plaza";
    case Flavor::Pagina: return "Hormiga Pagina";
    default: return "Void Hormiga";
    }
}

Flavor flavor_from_key(const std::string& key) {
    if (key == "calendar") return Flavor::Calendar;
    if (key == "maps" || key == "map") return Flavor::Maps;
    if (key == "notes" || key == "note") return Flavor::Notes;
    if (key == "plaza") return Flavor::Plaza;
    if (key == "pagina") return Flavor::Pagina; // Q168: its own key; `notes` stays Notes until Pagina reads notes
    return Flavor::Full;
}

Flavor default_flavor() {
#ifdef HORMIGA_APP_FLAVOR
    return flavor_from_key(HORMIGA_APP_FLAVOR);
#else
    return Flavor::Full;
#endif
}

Flavor flavor_from_program(const std::string& argv0) {
    std::string stem = std::filesystem::path(argv0).stem().string();
    for (auto& c : stem) c = (char)std::tolower((unsigned char)c);
    const std::string prefix = "voidhormiga-";
    return stem.rfind(prefix, 0) == 0 ? flavor_from_key(stem.substr(prefix.size())) : Flavor::Full;
}

std::vector<int> flavor_screens(Flavor f) {
    switch (f) {
    case Flavor::Calendar: return {kCalendar, kTasks, kMigos, kMigas, kSettings, kProfile};
    case Flavor::Maps: return {kMap, kNotes, kMigos, kMigas, kSettings, kProfile};
    case Flavor::Notes: return {kNotes, kCalendar, kTasks, kMigos, kMigas, kSettings, kProfile};
    case Flavor::Plaza: return {kPlaza, kMigos, kMigas, kSettings, kProfile};
    case Flavor::Pagina: return {kPagina, kTasks, kCalendar, kMigos, kMigas, kSettings, kProfile};
    default: {
        std::vector<int> all;
        for (int i = 0; i < kScreens; ++i) all.push_back(i);
        return all;
    }
    }
}

std::vector<int> flavor_default_bar(Flavor f) {
    switch (f) {
    case Flavor::Calendar: return {kCalendar, kTasks, kMigos};
    case Flavor::Maps: return {kMap, kMigas, kMigos};
    case Flavor::Notes: return {kNotes, kCalendar, kMigos};
    /* HORMIGA PLAZA'S BAR (2026-12-20, the author: "1 left, Plaza, 1 right"):
     * Profile | the square in the locked centre | Databases, and Settings a gear
     * on the app bar. Fixed: arranging it is not offered here. */
    case Flavor::Plaza: return {kProfile, kMigas};
    case Flavor::Pagina: return {kPagina, kTasks, kMigos};
    default: return default_bar();
    }
}

int flavor_home(Flavor f) {
    if (f == Flavor::Plaza) return kPlaza; // the centre, not a slot
    const auto bar = flavor_default_bar(f);
    return bar.empty() ? kData : bar.front();
}

bool flavor_allows(Flavor f, int s) {
    const auto screens = flavor_screens(f);
    return std::find(screens.begin(), screens.end(), s) != screens.end();
}

/* Map joined the default bar on 2026-10-04 (the clients' ask: a map on the
 * phone), in the place Notes had; Notes is a tap away in the gallery, and its
 * notes that are about a place show on the map. A bar someone arranged keeps
 * what they chose. */
std::vector<int> default_bar() { return {kData, kMap, kCalendar, kMigos}; }

std::vector<int> load_bar(Flavor f) {
    if (f == Flavor::Plaza) return flavor_default_bar(f); // fixed (see flavor_default_bar)
    std::vector<int> bar;
    const auto st = hormiga::app_settings::load();
    const auto mine = st.app_nav.find(flavor_key(f));
    const std::vector<std::string> none;
    const auto& saved = f == Flavor::Full ? st.phone_nav : mine == st.app_nav.end() ? none : mine->second;
    for (const auto& k : saved) {
        const int s = screen_by_key(k);
        if (s >= 0 && flavor_allows(f, s) && std::find(bar.begin(), bar.end(), s) == bar.end())
            bar.push_back(s);
    }
    return bar.empty() ? flavor_default_bar(f) : bar;
}

void save_bar(const std::vector<int>& bar, Flavor f) {
    auto st = hormiga::app_settings::load();
    auto& keys = f == Flavor::Full ? st.phone_nav : st.app_nav[flavor_key(f)];
    keys.clear();
    for (int s : bar) keys.push_back(screen_info(s).key);
    hormiga::app_settings::save(st);
}

} // namespace hormiga::phone

using namespace hormiga::phone;

void HormigaApp::enable_phone(bool touch, std::unique_ptr<maiz::TextInputPlatform> keyboard, float screen_density,
                              Flavor flavor) {
    phone = std::make_shared<PhoneUi>();
    phone->flavor = flavor;
    phone_flavor = flavor;
    phone->dp = density = screen_density < 1.0f ? 1.0f : screen_density;
    phone->touch = touch;
    phone->text_input = std::move(keyboard);
    phone->day = hormiga::today_days();
    phone->screen = phone->before_home = flavor_home(flavor);
    phone->bar = load_bar(flavor);
    if (ImGui::GetCurrentContext()) apply_theme(); // a sibling app wears its own colour (app.cpp, app_palette)
}

/* ── THE HORMIGA BUTTON'S GALLERY ─────────────────────────────────────────────
 * Every screen as a tile, two to a row: its icon, its name, one line of what it
 * is for, and a pin on the ones already on the bar. The ant at the top is the
 * button's own face, so the gallery reads as what the button opened. */
void HormigaApp::PhoneUi::home(HormigaApp& app, PhoneUi& ph, Frame&) {
    const float dp = ph.dp;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    {
        const ImVec2 at = ImGui::GetCursorScreenPos();
        const float r = 26.0f * dp;
        const ImVec4 acc = ImGui::GetStyle().Colors[ImGuiCol_CheckMark];
        draw_ant_button(dl, ImVec2(at.x + r, at.y + r), r, ImGui::GetColorU32(acc), IM_COL32(255, 255, 255, 240));
        ImGui::Dummy(ImVec2(2 * r, 2 * r));
        ImGui::SameLine();
        ImGui::BeginGroup();
        ImGui::Dummy(ImVec2(0, r * 0.25f));
        ImGui::PushFont(nullptr, ImGui::GetFontSize() * 1.2f);
        ImGui::TextUnformatted(flavor_full_name(ph.flavor));
        ImGui::PopFont();
        const std::string db = app.cur_miga.empty() ? std::string("an unsaved database")
                                                    : std::filesystem::path(app.cur_miga).stem().string();
        ImGui::TextDisabled("%s", db.c_str());
        ImGui::EndGroup();
    }
    ImGui::Spacing();
    const float gap = 10.0f * dp;
    const float w = (ImGui::GetContentRegionAvail().x - gap) * 0.5f, h = 118.0f * dp;
    const std::vector<int> screens = flavor_screens(ph.flavor);
    for (std::size_t i = 0; i < screens.size(); ++i) {
        const int s = screens[i];
        const ScreenInfo& in = screen_info(s);
        if (i % 2) ImGui::SameLine(0, gap);
        ImGui::PushID(s);
        const bool tapped = ImGui::InvisibleButton("##tile", ImVec2(w, h));
        const bool held = ImGui::IsItemActive();
        ImGui::PopID();
        const ImVec2 r0 = ImGui::GetItemRectMin(), r1 = ImGui::GetItemRectMax();
        dl->AddRectFilled(r0, r1, ImGui::GetColorU32(held ? ImGuiCol_FrameBgActive : ImGuiCol_FrameBg), 14.0f * dp);
        const float pad = 12.0f * dp, ir = 18.0f * dp;
        const ImVec2 ic(r0.x + pad + ir, r0.y + pad + ir);
        dl->AddCircleFilled(ic, ir, kind_colour(in.key));
        const float ipx = ImGui::GetFontSize() * 1.05f;
        const ImVec2 is = ImGui::GetFont()->CalcTextSizeA(ipx, FLT_MAX, 0, in.icon);
        dl->AddText(ImGui::GetFont(), ipx, ImVec2(ic.x - is.x * 0.5f, ic.y - is.y * 0.5f), IM_COL32_WHITE, in.icon);
        if (std::find(ph.bar.begin(), ph.bar.end(), s) != ph.bar.end()) // on the bar already
            dl->AddText(ImVec2(r1.x - pad - ImGui::CalcTextSize(ICON_FA_THUMBTACK).x, r0.y + pad),
                        ImGui::GetColorU32(ImGuiCol_TextDisabled), ICON_FA_THUMBTACK);
        dl->AddText(ImGui::GetFont(), ImGui::GetFontSize() * 1.08f, ImVec2(r0.x + pad, ic.y + ir + 6 * dp),
                    ImGui::GetColorU32(ImGuiCol_Text), in.label);
        const float sub = ImGui::GetFontSize() * 0.82f;
        dl->AddText(ImGui::GetFont(), sub, ImVec2(r0.x + pad, ic.y + ir + 8 * dp + ImGui::GetFontSize() * 1.1f),
                    ImGui::GetColorU32(ImGuiCol_TextDisabled), in.blurb, nullptr, w - 2 * pad);
        if (tapped) {
            ph.screen = s;
            ph.stacks[s].reset();
        }
    }
    ImGui::Spacing();
    if (flavor_allows(ph.flavor, kSettings))
        if (ImGui::Button(ICON_FA_BARS_STAGGERED "  Arrange the bar", ImVec2(-FLT_MIN, 0))) {
            ph.screen = kSettings;
            ph.stacks[kSettings].reset();
        }
}

void HormigaApp::phone_frame() {
    PhoneUi& ph = *phone;
    // FIRST, before any window: the platform keyboard's edits become this frame's
    // keystrokes; without one, the drawn keyboard eats its own touches (mobile.hpp)
    if (ph.text_input) maiz::text_input_frame(ph.text_session, ph.text_input.get());
    else maiz::keyboard(ph.keys, ph.touch);

    // a finger needs room: larger targets than the desktop's, everywhere
    const float dp = ph.dp; // the sizes below are design pixels; a phone's screen is ~3x
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(12 * dp, 10 * dp));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(10 * dp, 10 * dp));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14 * dp, 10 * dp));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 8.0f * dp);

    /* THE NETWORK. On the desktop the Share windows tick it; here there are no
     * windows, so the phone ticks it itself, and listens for shared databases
     * only while Migos is open (a beacon is a request nobody made while they
     * are reading their contacts). A phone that shares its database meets
     * requests to join it here, on any screen. */
    LanRuntime& rt = LanRuntime::of(*this);
    if (win_profile) { // the shared bodies' "Open profile": on a phone, the Profile screen
        win_profile = false;
        ph.screen = kProfile;
    }
    const bool plaza_app = ph.flavor == Flavor::Plaza;
    rt.discovering = ph.screen == kMigos || (plaza_app && ph.screen == kMigas && ph.db_tab == 1); // its Sharing is Migos
    // the GPS follows only while the map is on screen: a battery nobody asked to spend
    if (ph.screen != kMap)
        if (maiz::LocationPlatform* loc = maiz::location(); loc && loc->following()) loc->stop();
    LanRuntime::tick(*this, ImGui::GetTime());
    if (lan) LanRuntime::draw_request(*this);
    PhoneUi::person_sync(*this, ph); // the profile the apps share (phone_folders.cpp)

    /* HORMIGA CALENDAR IS ITS OWN LAYOUT (2026-12-04): a top bar, a drawer and
     * the calendar's views, not the screens around the Hormiga button. */
    if (ph.flavor == Flavor::Calendar) {
        PhoneUi::cal_app(*this, ph);
        draw_vault_modal();
        draw_busy_overlay();
        draw_toasts();
        ImGui::PopStyleVar(4);
        return;
    }

    // ── the navigation bar: reserve the bottom edge before anything else ─────
    {
        std::vector<hormiga::phone::NavItem> items;
        int current = -1;
        for (int i = 0; i < (int)ph.bar.size(); ++i) {
            const ScreenInfo& in = screen_info(ph.bar[i]);
            items.push_back({in.icon, plaza_app && ph.bar[i] == kMigas ? "Databases" : in.label,
                             ph.bar[i] == kMigos ? (int)rt.present.size() : 0});
            if (ph.bar[i] == ph.screen) current = i;
        }
        // Hormiga Plaza's centre is the square (all_out); every other app's is the gallery (the ant)
        const int t = hormiga::phone::nav_bar_centred(items, current, plaza_app ? ph.screen == kPlaza : ph.screen == kHome,
                                                      plaza_app ? hormiga::phone::draw_all_out_button
                                                                : hormiga::phone::draw_ant_button);
        if (t == hormiga::phone::kCentreTapped && plaza_app) {
            if (ph.screen == kPlaza) ph.stacks[kPlaza].reset(); // a second tap: back to the square
            ph.screen = kPlaza;
        } else if (t == hormiga::phone::kCentreTapped) {
            if (ph.screen == kHome) {
                ph.screen = ph.before_home;
            } else {
                ph.before_home = ph.screen;
                ph.screen = kHome;
            }
        } else if (t >= 0) {
            if (ph.bar[t] == ph.screen) ph.stacks[ph.screen].reset(); // a second tap: back to the top
            ph.screen = ph.bar[t];
        }
    }
    if (hormiga::phone::back_pressed() && !PhoneUi::folders_back(ph) && !PhoneUi::map_back(ph)) {
        if (ph.screen == kHome) ph.screen = ph.before_home;
        else if (!ph.stacks[ph.screen].pop() && ph.screen != flavor_home(ph.flavor))
            ph.screen = flavor_home(ph.flavor); // Back at a root goes home
    }
    const bool home_screen = ph.screen == kHome;
    PhoneUi::Frame f;
    f.stack = home_screen ? nullptr : &ph.stacks[ph.screen]; // bound AFTER Back may have moved us
    f.route = f.stack ? f.stack->top() : std::string("list");
    const bool is_detail = f.route.rfind("detail:", 0) == 0;
    const std::string rune = is_detail ? f.route.substr(7) : std::string();
    // a Pagina page left (Back, another screen, a card): it is written now
    if (pagina.st.dirty && !(ph.screen == kPagina && f.route.rfind("page:", 0) == 0)) pagina_commit();

    // Data, Calendar and Notes read the organization's mantle; the Antfarm its own
    const char* want = ph.screen == kData || ph.screen == kCalendar || ph.screen == kNotes || ph.screen == kMap ||
                               ph.screen == kTasks || ph.screen == kPagina
                           ? kDataMantle
                       : ph.screen == kAntfarm                                             ? nullptr
                                                                                           : nullptr;
    const std::string farm_mantle = antfarm_mantle(); // the `farm` mantle, once the database has it
    if (ph.screen == kAntfarm) want = farm_mantle.c_str();
    /* A database without that mantle (an empty one a tool wrote) refuses the
     * switch; asking again every frame queued a toast every frame. Once every
     * few seconds is enough to notice a mantle that arrives with a sync. */
    if (want && scene.mantle != want && ImGui::GetTime() - ph.use_failed_at > 5.0)
        if (!dispatch_and_reproject(std::string("use ") + want).ok) ph.use_failed_at = ImGui::GetTime();
    section = ph.screen == kAntfarm ? Antfarm : Data; // what the 0.1.4 presence fields say
    if (ph.screen != kAntfarm && ph.screen != kNotes && (ph.screen != kMap || is_detail)) { // these keep their own
        if (!is_detail) ed.selection.clear();
        else ed.selection = {rune}; // presence: the rune on MY screen is what I am on
    }

    // ── the app bar ──────────────────────────────────────────────────────────
    const maiz::SceneNode* open_node = is_detail ? scene.find(rune) : nullptr;
    const std::string title = home_screen ? std::string(flavor_name(ph.flavor))
                              : is_detail ? (open_node ? title_of(*open_node) : std::string("Removed"))
                              : f.route == "search" ? std::string("Search the map")
                              : f.route == "layers" ? std::string("Layers")
                              : f.route == "existing" ? std::string("Put something here")
                              : f.route.rfind("note:", 0) == 0 ? std::string("Note")
                              : ph.screen == kPlaza && f.route == "tags" ? std::string("Your tags")
                              : ph.screen == kPlaza && f.route.rfind("card:", 0) == 0 ? std::string("Near you")
                              : plaza_app && ph.screen == kMigas ? std::string("Databases")
                              : f.route.rfind("page:", 0) == 0
                                  ? (scene.find(f.route.substr(5)) ? title_of(*scene.find(f.route.substr(5))) : std::string("Document"))
                                          : std::string(screen_info(ph.screen).label);
    if (hormiga::phone::begin_app_bar(title.c_str(), home_screen || (f.stack && f.stack->can_pop()))) {
        if (home_screen) ph.screen = ph.before_home;
        else f.stack->pop();
    }
    if (!is_detail && (ph.screen == kData || ph.screen == kCalendar || ph.screen == kNotes || ph.screen == kTasks ||
                       (ph.screen == kMap && f.route == "list")))
        LanRuntime::draw_presence_strip(*this); // who else is here
    if (ph.screen == kCalendar && !is_detail) {
        ImGui::SameLine(std::max(ImGui::GetCursorPosX(), ImGui::GetWindowContentRegionMax().x -
                                                             ImGui::CalcTextSize("Today").x -
                                                             ImGui::GetStyle().FramePadding.x * 2));
        if (ImGui::SmallButton("Today")) ph.day = hormiga::today_days();
    }
    /* THE APP BAR'S TRAILING BUTTONS: the square's tags, and Hormiga Plaza's
     * Settings, a gear rather than a slot (the author, 2026-12-20). */
    {
        const bool tags = ph.screen == kPlaza && f.route == "list";
        const bool gear = plaza_app && ph.screen != kSettings;
        const float bw = ImGui::GetFrameHeight() * 1.3f;
        const int n = (int)tags + (int)gear;
        if (n) {
            ImGui::SameLine(std::max(ImGui::GetCursorPosX(), ImGui::GetWindowContentRegionMax().x - bw * (float)n -
                                                                 ImGui::GetStyle().ItemSpacing.x * (float)(n - 1)));
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
            if (tags && ImGui::Button(ICON_FA_TAGS "##tags", ImVec2(bw, 0))) f.stack->push("tags");
            if (tags && gear) ImGui::SameLine();
            if (gear && ImGui::Button(ICON_FA_GEAR "##settings", ImVec2(bw, 0))) {
                ph.screen = kSettings;
                ph.stacks[kSettings].reset();
            }
            ImGui::PopStyleColor();
        }
    }
    hormiga::phone::end_app_bar();

    // ── the screen: the work area between the two bars ───────────────────────
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(vp->WorkPos);
    // the system keyboard covers the bottom of the window (the navigation bar
    // first): the screen ends where the keyboard begins, so what you type into
    // can always be scrolled into view
    const float covered = std::max(0.0f, ph.text_session.covered_px - hormiga::phone::nav_bar_height());
    ImGui::SetNextWindowSize(ImVec2(vp->WorkSize.x, std::max(120.0f, vp->WorkSize.y - covered)));
    /* EACH PLACE KEEPS ITS OWN SCROLL (2026-09-27). All screens are one
     * window, so a card opened from halfway down a list opened halfway down its
     * own detail. Leaving a place remembers where it was; arriving starts at
     * the top, or where it was left. */
    {
        const std::string key = std::to_string(ph.screen) + ":" + f.route;
        if (key != ph.scroll_key) {
            if (ImGuiWindow* w = ImGui::FindWindowByName("##phone-screen"))
                if (!ph.scroll_key.empty()) ph.scroll_at[ph.scroll_key] = w->Scroll.y;
            auto was = ph.scroll_at.find(key);
            ImGui::SetNextWindowScroll(ImVec2(0.0f, was == ph.scroll_at.end() ? 0.0f : was->second));
            ph.scroll_key = key;
        }
    }
    // the Antfarm's graph and the map are canvases that pan themselves: their screen must not scroll
    // the plaza's square too, once it is on (before, it is a page of words and a button)
    const bool map_canvas = (ph.screen == kMap || (ph.screen == kPlaza && hormiga::plazalive::on())) && f.route == "list";
    const bool canvas = (ph.screen == kAntfarm && ph.farm_graph && !is_detail) || map_canvas;
    if (map_canvas) ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0)); // the map runs edge to edge
    ImGui::Begin("##phone-screen", nullptr,
                 ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                     ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoBringToFrontOnFocus |
                     ImGuiWindowFlags_NoSavedSettings |
                     (canvas ? ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse : 0));
    if (map_canvas) ImGui::PopStyleVar();

    if (home_screen) {
        PhoneUi::home(*this, ph, f);
    } else if (is_detail && ph.screen != kAntfarm) {
        if (open_node) {
            PhoneUi::detail(*this, ph, f, *open_node);
        } else {
            // removed on this device or another one while it was open
            maiz::dim_wrapped("This was removed, here or on another device.");
            if (ImGui::Button("Back")) f.stack->pop();
        }
    } else {
        switch (ph.screen) {
        case kData: PhoneUi::data(*this, ph, f); break;
        case kCalendar: PhoneUi::calendar(*this, ph, f); break;
        case kMap: PhoneUi::map(*this, ph, f); break;
        case kNotes: PhoneUi::notes(*this, ph, f); break;
        case kMigos: PhoneUi::migos(*this, ph, f); break;
        case kMigas: PhoneUi::migas(*this, ph, f); break;
        case kProfile: PhoneUi::profile(*this, ph, f); break;
        case kSettings: PhoneUi::settings(*this, ph, f); break;
        case kAntfarm: PhoneUi::antfarm(*this, ph, f); break;
        case kTasks: PhoneUi::tasks(*this, ph, f); break;
        case kPlaza: PhoneUi::plaza(*this, ph, f); break;
        case kPagina: PhoneUi::pagina(*this, ph, f); break;
        default: break;
        }
    }
    ImGui::End();
    PhoneUi::flush_note(*this, ph);

    if (!home_screen && !is_detail && f.route == "list") PhoneUi::add_button(*this, ph, f);

    for (const auto& c : f.out) dispatch_and_reproject(c);
    if (maiz::draw_snackbar(ph.snack)) dispatch_and_reproject("undo");

    draw_vault_modal(); // a joined database may carry sealed credentials
    draw_busy_overlay();
    draw_toasts();
    ImGui::PopStyleVar(4);
}

/* The add button, where a screen has one thing it adds. */
void HormigaApp::PhoneUi::add_button(HormigaApp& app, PhoneUi& ph, Frame& f) {
    if (ph.screen == kData) { // the kinds a field worker adds
        /* THE DATABASE'S OWN KINDS FIRST (2026-10-07, domain/kinds.hpp): a
         * store adds products, a home devices. Then the people and events every
         * database has. Each as the database calls it. Seven at most: a speed
         * dial longer than that is a list, and Data's palette is the list. */
        std::vector<std::string> labels, glyphs;
        const auto& reg = hormiga::kinds::current();
        for (const hormiga::kinds::Kind* k : reg.own())
            if (k->palette && glyphs.size() < 4) glyphs.push_back(k->glyph);
        for (const char* g : {"contact", "organization", "event"})
            if (glyphs.size() < 7) glyphs.push_back(g);
        for (const auto& g : glyphs) labels.push_back(reg.title(g));
        const int pick = maiz::speed_dial("##phone-add", ICON_FA_PLUS, labels, ph.dial_open);
        if (pick >= 0 && pick < (int)glyphs.size()) {
            ph.dial_open = false;
            app.new_rune(glyphs[(size_t)pick]); // mints (device-scoped), tags, selects
            if (!app.ed.selection.empty()) f.stack->push("detail:" + app.ed.selection.front());
        }
    } else if (ph.screen == kNotes) {
        notes_add(app, ph, f); // a blank note, today's, or one from a template (phone_notes.cpp)
    } else if (ph.screen == kPagina) {
        pagina_add(app, ph, f); // a document from a template (phone_pagina.cpp)
    }
}
