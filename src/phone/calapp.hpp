/* phone/calapp.hpp — Hormiga Calendar's own face (2026-12-04).
 *
 * The author, after 0.5.0: "the calendar app looks too much like hormiga ...
 * the main reason i wanted a whole app just for the calendar is because i don't
 * quite like the ui of the current calendar ... this is fundamentally a
 * different layout than hormiga and requires a different UX."
 *
 * So Hormiga Calendar no longer wears the phone Hormiga's chrome (the bar of
 * screens around the ant button). It is laid out as calendars people already
 * know are:
 *
 *   the top      ≡  the month's name, a search that finds a month, today,
 *                and "Tasks"
 *   the body     the view: Month when the app opens (the month you are in),
 *                or Schedule, Day, 3 days, Week, Year; a day tapped anywhere
 *                opens that day
 *   the drawer   (≡) the views, then the LAYERS (calendars a person switches
 *                on and off; a layer is a `calview` rune, Q145), then
 *                Settings and the rest
 *   the corner   + : a new event or a new task, on the day in view
 *
 * Underneath it is still Hormiga: the same dispatcher, sync, Antfarm and
 * .miga. Every layout decision that is arithmetic lives in
 * domain/timeline.hpp (pure, tested); these files draw it.
 *
 *   calapp.cpp        the shell: top bar, drawer, search, +, the routes,
 *                     what is on the calendar (occurrences, layers), settings
 *   calapp_views.cpp  Month, Year, Day / 3 days / Week, Schedule
 *   calapp_edit.cpp   one entry's page: when, repeats, layer, where, and,
 *                     for a task, its phase and its parts */
#pragma once

#include "phone/phone_ui.hpp"

#include "domain/tasks.hpp"
#include "domain/timeline.hpp"

#include <set>
#include <string>
#include <vector>

namespace hormiga::phone::cal {

namespace tl = hormiga::timeline;

/* One thing on the calendar over a run of days: a single-day entry on its day,
 * or a span (a trip, a term) over all of its days. */
struct Occ {
    const maiz::SceneNode* node = nullptr;
    tl::Span span;          // its days, and its minutes when it is timed
    unsigned col = 0;       // its colour: its layer's, else its kind's
    bool incident = false;
    bool task = false, done = false;
    std::string title;
};

/* A layer: a `calview` rune, its filter deciding what is on it. */
struct Layer {
    const maiz::SceneNode* node = nullptr;
    std::string name, title, filter, kind; // kind: all | events | incidents
    unsigned col = 0;
    bool shown = true;
};

/* Layers' colours, offered when one is made (the first unused is given). */
// as ImU32 (ABGR): #2f7fd8 #2e9e5b #8a5cd1 #d4a017 #d8572f #1f9e9e #c2477f #6b7280
inline constexpr unsigned kLayerColours[] = {0xffd87f2f, 0xff5b9e2e, 0xffd15c8a, 0xff17a0d4,
                                             0xff2f57d8, 0xff9e9e1f, 0xff7f47c2, 0xff80726b};

} // namespace hormiga::phone::cal

struct HormigaApp::PhoneUi::CalUi {
    using View = hormiga::timeline::View;
    View view = View::Month;
    long long anchor = 0;       // the day the view is on
    int week_start = 0;         // 0 Sunday, 1 Monday (this device's choice)
    bool show_done = true;      // finished tasks on the calendar, at their moment
    bool drawer = false;
    bool tasks_word = true;     // the top bar has room for the word "Tasks" beside its icon
    float drawer_t = 0.0f;      // 0 closed .. 1 open, animated
    char find[64] = {};         // the month search
    bool find_open = false;
    std::set<std::string> hidden; // layers switched off here ("" = what is on no layer)
    bool prefs_loaded = false;

    // a horizontal swipe on a view steps it (one gesture, shared by the views)
    bool swiping = false;
    float swipe_dx = 0.0f;

    // the timed views' scroll, set once so they open on the working day
    bool hours_scrolled = false;
    int year_from = 0, year_to = 0; // the Year view's run of years
    int schedule_days = 120;        // how far Schedule reaches
    bool strip_all = false;         // the hour views show every whole-day lane, not three
    double settle_until = 0.0;      // a button that swapped in place ignores taps until then

    // what is on the calendar over a range, kept while nothing changes
    long long cached_d0 = 1, cached_d1 = 0;
    unsigned cached_gen = ~0u;
    std::size_t cached_layers = 0;
    std::vector<hormiga::phone::cal::Occ> cached;

    // the entry page's own state
    std::string editing;           // the rune it shows
    std::string fresh;             // made by + just now: left without a title, it is removed
    char title_buf[200] = {};
    char where_buf[200] = {};
    std::vector<char> notes_buf = std::vector<char>(4096, 0);
    char start_buf[16] = {}, end_buf[16] = {};
    int picking = 0;               // 0 none, 1 the first day, 2 the last day
    long long pick_month = 0;      // the month the day picker shows
    char split_buf[600] = {};      // "Split into smaller tasks": one per line
    bool split_open = false;
    std::string confirm_delete;

    // a layer's page
    char layer_title[96] = {};
    char layer_filter[160] = {};

    // ── the shell (calapp.cpp) ───────────────────────────────────────────────
    static void frame(HormigaApp& app, PhoneUi& ph, CalUi& c);
    static void top_bar(HormigaApp& app, PhoneUi& ph, CalUi& c, Frame& f);
    static void drawer_panel(HormigaApp& app, PhoneUi& ph, CalUi& c, Frame& f);
    static void find_results(HormigaApp& app, PhoneUi& ph, CalUi& c);
    static void add_button(HormigaApp& app, PhoneUi& ph, CalUi& c, Frame& f);
    static void settings_page(HormigaApp& app, PhoneUi& ph, CalUi& c, Frame& f);
    static void layer_page(HormigaApp& app, PhoneUi& ph, CalUi& c, Frame& f, const std::string& name);
    static std::vector<hormiga::phone::cal::Layer> layers(HormigaApp& app, CalUi& c);
    /* Everything shown between two days (inclusive), its layers applied. */
    static const std::vector<hormiga::phone::cal::Occ>& range(HormigaApp& app, CalUi& c, long long d0, long long d1);
    /* A new event or task on a day (at a minute, or all day when -1), named and
     * opened on its page. */
    static std::string make(HormigaApp& app, CalUi& c, bool task, long long day, int minute);
    static void go(CalUi& c, View v, long long day);
    static void save_prefs(CalUi& c);
    /* A step of a horizontal swipe over the rectangle drawn last: -1, 0, +1. */
    static int swipe_step(CalUi& c, ImVec2 p0, ImVec2 p1, float dp);

    // ── the views (calapp_views.cpp) ─────────────────────────────────────────
    static void month(HormigaApp& app, PhoneUi& ph, CalUi& c, Frame& f);
    static void year(HormigaApp& app, PhoneUi& ph, CalUi& c, Frame& f);
    static void hours(HormigaApp& app, PhoneUi& ph, CalUi& c, Frame& f, int days);
    static void schedule(HormigaApp& app, PhoneUi& ph, CalUi& c, Frame& f);
    /* A bar for an occurrence, its title clipped inside it. */
    static void bar(ImDrawList* dl, ImVec2 p0, ImVec2 p1, const hormiga::phone::cal::Occ& o, float dp, bool cut_l,
                    bool cut_r);

    // ── one entry's page (calapp_edit.cpp) ───────────────────────────────────
    static void entry_page(HormigaApp& app, PhoneUi& ph, CalUi& c, Frame& f, const maiz::SceneNode& n);
    static bool day_picker(CalUi& c, long long& day, float dp);
};
