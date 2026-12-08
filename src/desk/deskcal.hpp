/* desk/deskcal.hpp — Hormiga Calendar on a desktop (2026-12-07).
 *
 * The author: "make the hormiga calander into a desktop application as well.
 * take the philosophies and UI/UX of the current calander application and
 * convert it into a desktop version ... (windows and linux) ... these more
 * specific applications allow for a more focused perspective on building and
 * managing a shared database ... I would mostly want everything from a calander
 * app on the phone to be able to sync and be present for the desktop version as
 * well (mostly tasks, as tasks are unique and not really on the current hormiga
 * desktop thing)."
 *
 * So `voidhormiga-calendar` (or `--app calendar`) opens a DESKTOP window laid
 * out as the phone's Calendar is, translated for a mouse, a keyboard and a wide
 * screen (okf/concepts/sections/calendar-desktop.md):
 *
 *   the phone's                      the desktop's
 *   ≡ drawer (views, layers, rest)   a sidebar that stays: + Create, a small
 *                                    month, the views, the layers, the rest
 *   top bar: month, Find a month,    a toolbar: Today, ‹ ›, the month, Find a
 *   today, Tasks                     month, the views, Tasks
 *   Tasks, a screen                  Tasks, a pane BESIDE the calendar: drag a
 *                                    task onto a day or an hour to plan it
 *   an entry's page, a screen        the same page, in a panel on the right
 *   hold, then drag                  press and drag: draw, move, and (new)
 *                                    stretch a block by its lower edge
 *   the quick sheet                  a quick popover where you clicked
 *   swipe a task                     hover buttons and a right-click menu
 *
 * Underneath it is the phone's Calendar, not a copy of it: the same CalUi state
 * and data (what is on a range of days, layers, making an entry, a layer's tags),
 * the same pages (an entry's, a layer's, Evolve, Trash, settings), the same
 * dispatcher, sync and .miga. The pages draw into a PhoneUi this window owns
 * (never `app.phone`: the app stays a desktop app, so device paths, the farm's
 * device record and saving are a desktop's). What is new is the shell and the
 * views, drawn for a pointer.
 *
 *   deskcal.cpp        the shell: menu, toolbar, sidebar, the panel and its
 *                      routes, keyboard, the find box, taking turns with the
 *                      other apps through the .miga
 *   deskcal_views.cpp  Month (weeks that scroll), Day / 3 days / Week, Schedule;
 *                      Year is the phone's linear years as they are
 *   deskcal_tasks.cpp  the Tasks pane, the quick popover */
#pragma once

#include "phone/calapp.hpp"

#include <string>

struct HormigaApp::DeskCal {
    using CalUi = HormigaApp::PhoneUi::CalUi;
    using Frame = HormigaApp::PhoneUi::Frame;
    using View = hormiga::timeline::View;

    PhoneUi ph; // the phone Calendar's state and pages draw into this one
    CalUi& cal() { return *ph.cal_ui; }

    // ── the frame's parts, sized by the person (kept on this device) ─────────
    bool sidebar = true;
    bool tasks = true;         // the Tasks pane beside the calendar
    float side_w = 252.0f, panel_w = 392.0f;
    bool prefs_loaded = false;

    // the small month in the sidebar: the first day of the month it shows
    long long mini = 0;
    long long mini_for = -1;   // the anchor it last followed

    // Month: weeks scrolled continuously (the phone's "scroll in the month view")
    long long top_week = 0;    // the first day of the week at the top
    long long top_for = -1;    // the anchor the weeks were last placed for
    float wheel = 0.0f;        // wheel notches not yet a week
    std::string more_day_open; // "+N more": the day whose list is open ("" none)
    long long more_day = 0;

    /* ONE GESTURE AT A TIME ON THE VIEWS. Press on empty time or a day and drag:
     * a new block (kDraw) or a run of days (kDays). Press on an entry and drag:
     * it moves (kMove); on a block's lower edge: it stretches (kResize). A press
     * that never moves is a click: it opens the entry, or the popover. */
    enum { kNone, kDraw, kDays, kMove, kResize };
    struct Gesture {
        int kind = kNone;
        bool moved = false;
        std::string name;        // the entry pressed (kMove, kResize)
        long long day0 = 0;      // where it began: the day pressed, or the day the entry is shown on
        long long day = 0;       // where it is now
        int t0 = -1, t1 = -1;    // the entry's minutes as shown (-1: whole days)
        int pressed = 0;         // the minute pressed
        int now = 0;             // the minute under the pointer
        int grab = 0;            // minutes between the entry's start and the pointer
        int at = 0;              // where a moved block would start
        unsigned col = 0;
        std::string title;
        bool whole = false;      // an entry of whole days (moved by days only)
        bool locked = false;     // pressed on an entry that does not move (a done task, an incident): a click
        bool on_number = false;  // pressed on a day's number: a click opens that day
    } g;

    // the quick popover: where it opens, and whether it was placed yet
    ImVec2 add_at = ImVec2(-1, -1);
    long long add_last = -1;     // a run of days: its last day (-1: one day)
    char add_start[16] = {}, add_end[16] = {};
    int add_frames = 0;          // frames since it opened: the click that opened it is not a click outside

    // the entry the panel shows (drawn outlined on the views)
    std::string selected;
    // the find box
    char find[64] = {};
    bool find_open = false, find_focus = false;
    bool keys_open = false;      // the keyboard shortcuts window
    // the Tasks pane's own: which row the pointer is over, a rename in place
    std::string hover_task;

    // taking turns with the other apps through the .miga (deskcal.cpp)
    bool was_focused = true;

    // ── deskcal.cpp ──────────────────────────────────────────────────────────
    static void frame(HormigaApp& app, DeskCal& d);
    static void menu_bar(HormigaApp& app, DeskCal& d, Frame& f);
    static void toolbar(HormigaApp& app, DeskCal& d, Frame& f);
    static void sidebar_panel(HormigaApp& app, DeskCal& d, Frame& f, ImVec2 p, ImVec2 s);
    static void mini_month(HormigaApp& app, DeskCal& d);
    static void layer_rows(HormigaApp& app, DeskCal& d, Frame& f);
    static void right_panel(HormigaApp& app, DeskCal& d, Frame& f, ImVec2 p, ImVec2 s);
    static void find_results(HormigaApp& app, DeskCal& d, ImVec2 under);
    static void keyboard(HormigaApp& app, DeskCal& d, Frame& f);
    static void shortcuts_window(DeskCal& d);
    static void take_turns(HormigaApp& app, DeskCal& d);
    static void save_prefs(DeskCal& d);
    /* Open an entry in the panel (and select it). */
    static void open(DeskCal& d, Frame& f, const std::string& name);
    /* Go to a view on a day (the phone's `go`, and the month's weeks follow). */
    static void go(DeskCal& d, View v, long long day);
    /* A splitter between two parts: dragged, it changes `w` by the movement
     * (`dir` -1 when the part is on the right). True on release. */
    static bool splitter(const char* id, ImVec2 p, float h, float& w, float dir, float lo, float hi);

    // ── deskcal_views.cpp ────────────────────────────────────────────────────
    static void month(HormigaApp& app, DeskCal& d, Frame& f);
    static void hours(HormigaApp& app, DeskCal& d, Frame& f, int ndays);
    static void schedule(HormigaApp& app, DeskCal& d, Frame& f);
    /* An entry's tooltip: its title, when, its layers. */
    static void entry_tip(HormigaApp& app, DeskCal& d, const hormiga::phone::cal::Occ& o);
    /* What a released gesture writes (move, stretch), or the popover it opens. */
    static void land(HormigaApp& app, DeskCal& d, Frame& f);
    /* A task dropped from the pane on a day (t0 -1: all day) or an hour. */
    static void plan_task(HormigaApp& app, DeskCal& d, Frame& f, const std::string& name, long long day, int t0);

    // ── deskcal_tasks.cpp ────────────────────────────────────────────────────
    static void tasks_pane(HormigaApp& app, DeskCal& d, Frame& f);
    /* The quick popover, opened by a click or a drag on the views, + Create, C. */
    static void open_add(DeskCal& d, bool task, long long day, int t0, int t1, ImVec2 at, long long last = -1);
    static void add_popover(HormigaApp& app, DeskCal& d, Frame& f);
};

/* The payload of a task dragged out of the Tasks pane (its rune's name). */
inline constexpr const char* kDeskTaskDrag = "HORMIGA_TASK";
