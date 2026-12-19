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
 *                     for a task, its phase and its parts
 *
 * Round two (2026-12-04, "it just doesn't really 'flow' easily"):
 *
 *   calapp_add.cpp    the QUICK SHEET a new thing is made in (a tap or a drawn
 *                     block on the hours, the +, Tasks): title, event or task,
 *                     its layers, Save / More...; nothing is written until Save
 *   calapp_layers.cpp the drawer's layer rows (eye, select for new things, edit)
 *                     and a layer's page (name, colour, the tags it gives)
 *   calapp_tasks.cpp  the Calendar's Tasks: swipe a task to Edit, Evolve or
 *                     Delete; the Evolve page and its history; the Trash
 *
 * Round three (2026-12-06): a held block moves (calapp_views.cpp, `move`); Day
 * keeps room to the right; 3 days and Week get a row to step by; Save works on
 * the first press (keyboard_cover); nothing scrolls sideways (pin_sideways);
 *
 *   calapp_tags.cpp   the tag field (an entry's page, a task's Edit) with
 *                     Hormiga's tag giving carried over, and a task's pills;
 *                     Tasks gets a tag Filter */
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
    bool into = false; // selected: new things go on it
};

/* A layer's filter is a single tag ("layer:school") when a thing can be put on
 * it by tagging it; a richer query is shown, never written to. */
bool simple_tag(const std::string& f);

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
    char layer_gives[200] = {};
    std::set<std::string> into;    // layers selected for new things (this device's, calendar.into)

    // ── round two ────────────────────────────────────────────────────────────
    // the month list: a run of months stacked, scrolled continuously
    int month_from = 0, month_count = 0;  // as timeline::month_index
    long long month_seen = -1;            // the anchor the list last scrolled to or reported
    float month_shift = -1.0f;            // a scroll to go to next frame (-1 none)
    float month_row = 0.0f;               // a week's height when the list was laid out

    // drawing a block on the hours
    int draw_state = 0;                   // 0 none, 1 pressed on empty time, 2 drawing
    long long draw_day = 0;
    int draw_pressed = 0, draw_now = 0;   // minutes of the day
    bool draw_armed = false;              // held still long enough: the hours stop scrolling

    // the quick sheet
    struct Adding {
        bool open = false, focus = false;
        bool task = false;
        long long day = -1;               // -1: someday (a task)
        int t0 = -1, t1 = -1;             // minutes; -1: all day
        bool all_day = false, someday = false; // switched in the sheet (the times are kept)
        std::set<std::string> layers;     // the layers it will be on
    } add;
    char add_title[200] = {};

    // ── round three (2026-12-06) ─────────────────────────────────────────────
    // moving a block on the hours: held still on it until it lifts, then dragged
    struct Moving {
        int state = 0;          // 0 none, 1 pressed on a block, 2 lifted (held still), 3 moved
        std::string name;       // the rune
        long long shown_day = 0; // the day the block was shown on (a repeat's occurrence)
        int t0 = 0, t1 = 0;     // its minutes as shown
        int grab = 0;           // minutes between its start and the finger
        long long day = 0;      // where it would land
        int at = 0;
        unsigned col = 0;       // drawn as itself while it moves
        std::string title;
    } move;
    char tag_add[64] = {};      // the tag field's add box (calapp_tags.cpp)
    std::string tag_add_for;    // whose add box it is: it empties when another opens

    // Tasks (calapp_tasks.cpp)
    maiz::SwipeListState swipe;
    std::string edit_task;                // the edit sheet's task ("" closed)
    bool edit_focus = false;              // just opened: take the focus once
    char edit_title[200] = {};
    std::vector<std::string> edit_tags;   // its tags as the sheet holds them until Save
    std::set<std::string> task_filter;    // Tasks shows what carries every one of these
    bool filter_open = false;
    std::vector<char> edit_notes = std::vector<char>(4096, 0);
    std::string evolving;                 // the Evolve page's task, loaded
    char evo_title[200] = {};
    char evo_note[200] = {};
    char evo_parts[1200] = {};
    int evo_phase = 1;
    std::set<std::string> evo_drop;       // parts to drop (to the trash)
    bool trash_confirm_empty = false;
    char task_quick[200] = {};            // a new task has no day unless given one (the author, 2026-12-18)
    bool task_show_done = false;
    std::set<std::string> task_exclude;   // ...and carries none of these: a tag's second tap hides it
    bool task_order = false;              // Order mode: tasks move up and down in priority

    // ── the shell (calapp.cpp) ───────────────────────────────────────────────
    static void frame(HormigaApp& app, PhoneUi& ph, CalUi& c);
    static void top_bar(HormigaApp& app, PhoneUi& ph, CalUi& c, Frame& f);
    static void drawer_panel(HormigaApp& app, PhoneUi& ph, CalUi& c, Frame& f);
    static void find_results(HormigaApp& app, PhoneUi& ph, CalUi& c);
    static void add_button(HormigaApp& app, PhoneUi& ph, CalUi& c, Frame& f);
    static void settings_page(HormigaApp& app, PhoneUi& ph, CalUi& c, Frame& f);
    static std::vector<hormiga::phone::cal::Layer> layers(HormigaApp& app, CalUi& c);
    /* Everything shown between two days (inclusive), its layers applied. */
    static const std::vector<hormiga::phone::cal::Occ>& range(HormigaApp& app, CalUi& c, long long d0, long long d1);
    /* A new event or task: on a day (-1: someday), from t0 to t1 (-1: all day),
     * titled, on these layers (their tags and the tags they give), its history
     * begun. Its name, or "" (said in a toast). `last_day` past `day` makes it a
     * span of days (the desktop's drag across days, desk/deskcal_tasks.cpp). */
    static std::string make(HormigaApp& app, CalUi& c, bool task, long long day, int t0, int t1,
                            const std::string& title, const std::set<std::string>& on_layers,
                            long long last_day = -1);
    static void go(CalUi& c, View v, long long day);
    static void save_prefs(CalUi& c);
    /* A step of a horizontal swipe over the rectangle drawn last: -1, 0, +1. */
    static int swipe_step(CalUi& c, ImVec2 p0, ImVec2 p1, float dp);
    /* What the keyboard covers, HELD STILL while a finger is down and on the frame
     * it lifts: a tap on Save ends the text field, the keyboard starts to close,
     * and a sheet laid out above it slid out from under the finger before it
     * lifted, so the tap missed and Save took two (round three, item 6). */
    static float keyboard_cover(const PhoneUi& ph);
    /* The window just begun never scrolls sideways (calapp.cpp, round three). */
    static void pin_sideways();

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
    /* Delete = to the trash (domain/trash.hpp): the batch, and a snackbar to undo. */
    static void to_trash(HormigaApp& app, PhoneUi& ph, Frame& f, const maiz::SceneNode& n);

    // ── the quick sheet (calapp_add.cpp) ─────────────────────────────────────
    static void open_add(CalUi& c, bool task, long long day, int t0, int t1);
    static void add_sheet(HormigaApp& app, PhoneUi& ph, CalUi& c, Frame& f);

    // ── layers (calapp_layers.cpp) ───────────────────────────────────────────
    static void drawer_layers(HormigaApp& app, PhoneUi& ph, CalUi& c);
    static void layer_page(HormigaApp& app, PhoneUi& ph, CalUi& c, Frame& f, const std::string& name);
    /* What putting `n` (by name, of this glyph) on these layers writes: their
     * tags and the tags they give, as one `tag` command ("" when none). */
    static std::string layer_tag_command(HormigaApp& app, CalUi& c, const std::string& name,
                                         const std::set<std::string>& on_layers);

    // ── Tasks (calapp_tasks.cpp) ─────────────────────────────────────────────
    static void tasks_screen(HormigaApp& app, PhoneUi& ph, CalUi& c, Frame& f);
    static void edit_sheet(HormigaApp& app, PhoneUi& ph, CalUi& c, Frame& f);
    static void evolve_page(HormigaApp& app, PhoneUi& ph, CalUi& c, Frame& f, const maiz::SceneNode& n);
    static void trash_page(HormigaApp& app, PhoneUi& ph, CalUi& c, Frame& f);
    /* Lines a person typed ("- milk\n- eggs") as new parts: (unique name,
     * title), blank lines and list marks dropped. */
    static std::vector<std::pair<std::string, std::string>> new_parts(HormigaApp& app, const std::string& lines);

    // ── tags (calapp_tags.cpp, round three) ──────────────────────────────────
    /* A tag a person reads as theirs: not its kind (type:), its phase (status:),
     * who may see it (clearance:), the task box, nor a layer's own tag (that is
     * shown as the layer). */
    static bool shown_tag(const std::vector<hormiga::phone::cal::Layer>& ls, const std::string& t);
    /* The tag field, as Hormiga gives tags: what a layer GIVES in the layer's
     * colour, linked (a tap opens the layer, where it is changed); what the
     * thing carries itself, each with an x; what a layer over it offers and it
     * lacks, outlined; and a box that finds the database's tags as you type.
     * `have` is the tags as the caller holds them. Returns one change this frame:
     * "+tag", "-tag", or "". */
    static std::string tag_field(HormigaApp& app, PhoneUi& ph, CalUi& c, Frame& f, const maiz::SceneNode& n,
                                 const std::vector<std::string>& have);
    /* Small pills for a row's tags: its layers in their colours, then its own
     * tags, from x along a line at y, clipped at x_max. */
    static void tag_pills(ImDrawList* dl, const std::vector<hormiga::phone::cal::Layer>& ls,
                          const maiz::SceneNode& n, float x, float y, float x_max, float dp);

    // ── Tasks' filter, order and priority, one for the phone's list and the
    // desktop's pane (calapp_tasks.cpp, 2026-12-18) ──────────────────────────
    /* Order and Filter, on the line it is called on, at its right end. */
    static void task_tools(CalUi& c);
    /* The filter's chips: the layers and tags the tasks carry. A tap shows only
     * what carries it, a second hides what carries it, a third lets it go. */
    static void task_filter_chips(CalUi& c, const std::vector<hormiga::phone::cal::Layer>& ls,
                                  const std::vector<const maiz::SceneNode*>& all, bool small, const char* none);
    static bool task_passes(const CalUi& c, const maiz::SceneNode& n);
    /* The tasks that pass, by bucket; each open bucket in priority order
     * (domain/priority.hpp), the unordered after, by day and time. */
    static void task_buckets(const HormigaApp& app, const CalUi& c, const std::vector<const maiz::SceneNode*>& all,
                             long long today, std::vector<const maiz::SceneNode*> (&by)[5]);
    /* A row in Order mode: its title and day, and arrows that move it up or
     * down `list` (one batch, domain/priority.hpp). `h` is its height. */
    static void order_row(HormigaApp& app, Frame& f, const std::vector<const maiz::SceneNode*>& list, std::size_t i,
                          float h, float dp, bool phone);
};
