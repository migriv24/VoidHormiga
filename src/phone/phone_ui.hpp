/* phone/phone_ui.hpp — the phone front-end's own state and its screens, shared
 * by the files of src/phone/ and nobody else.
 *
 * HormigaApp::PhoneUi is a nested type, so its static members may read the
 * app's private parts the way HormigaApp's own methods do. That is what lets the
 * screens live in several files without a line more in app.hpp (which is at its
 * budget): each screen is `static void x(HormigaApp&, PhoneUi&, Frame&)`.
 *
 * THE SCREENS (the author, 2026-09-25). Seven places a person can go, plus the
 * database manager this change adds: any four sit on the navigation bar, in the
 * order the person chose in Settings, around one locked centre button, the
 * Hormiga button, which opens a gallery of all of them. Keys are stable strings
 * because they are saved (app_settings.phone_nav); indices are not. */
#pragma once

#include "app/app_internal.hpp"
#include "app/lan_share.hpp"
#include "platform/app_settings.hpp"
#include "phone/flavor.hpp"
#include "phone/nav.hpp"
#include "voidmaiz/mobile.hpp"
#include "voidmaiz/textinputview.hpp"

#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace hormiga::phone {

// appended, never reordered: a screen's number is an index, its key (kInfo) is what is saved
enum Screen { kData, kCalendar, kMap, kNotes, kMigos, kMigas, kProfile, kSettings, kAntfarm, kTasks, kPlaza, kPagina, kScreens };
inline constexpr int kHome = 100; // the Hormiga button's gallery: not a screen, not on the bar

struct ScreenInfo {
    const char* key;   // saved: never rename
    const char* icon;
    const char* label; // one word, on the bar
    const char* blurb; // one line, in the gallery
};
const ScreenInfo& screen_info(int s);
int screen_by_key(const std::string& key); // -1 when unknown

/* The bar's four slots. Defaults: Data, Calendar | Hormiga | Notes, Migos. */
std::vector<int> default_bar();
/* From this device's settings, filtered to the flavour's screens; the flavour's
 * default bar if unset or everything it saved is off the flavour. */
std::vector<int> load_bar(Flavor f);
void save_bar(const std::vector<int>& bar, Flavor f);

// ── what a card says (phone_data.cpp) ─────────────────────────────────────────
std::string title_of(const maiz::SceneNode& n);
std::string subtitle_of(const maiz::SceneNode& n);
ImU32 kind_colour(const std::string& glyph);
const char* kind_icon(const std::string& glyph);
std::string kind_label(const std::string& glyph);
std::string lower(std::string s);
std::string human_bytes(long long b);

/* Requests a phone makes of the system (document_arrived tells them apart). */
enum DocRequest { kDocPhoto = 1, kDocImportMiga = 2, kDocExportMiga = 3, kDocOpened = -1 };

} // namespace hormiga::phone

struct HormigaApp::PhoneUi {
    hormiga::phone::Flavor flavor = hormiga::phone::Flavor::Full; // full, calendar, maps or notes
    int screen = hormiga::phone::kData;
    int db_tab = 0;                   // Hormiga Plaza's Databases: 0 the databases, 1 sharing (Migos)
    int before_home = hormiga::phone::kData; // where the Hormiga button was pressed
    hormiga::phone::Stack stacks[hormiga::phone::kScreens];
    std::vector<int> bar;             // the navigation bar's slots (screen ids)
    bool touch = false;               // a real finger: the drawn keyboard, if nothing better
    maiz::KeyboardState keys;
    /* THE PLATFORM'S KEYBOARD (Android's, through org.voidmaiz.MaizActivity),
     * when the shell found one. It is the keyboard; the drawn one above is only
     * for a touch host that has none (the author, 2026-09-23: "Custom keyboard is
     * too much of a hassle ... we should focus on the integration of the
     * keyboard"). */
    std::unique_ptr<maiz::TextInputPlatform> text_input;
    maiz::TextInputSession text_session;
    maiz::SwipeListState swipe;
    maiz::SnackbarState snack;
    bool dial_open = false;           // the Data screen's add button
    char search[96] = {};
    std::string kind;                 // "" = every kind
    long long day = 0;                // the calendar's selected day (days since 1970)
    char quick[160] = {};             // the calendar's one-line add
    bool quick_task = false;          // ...adds a private task, not an event
    // Tasks (phone_tasks.cpp, 2026-12-03)
    char task_quick[160] = {};        // the Tasks screen's one-line add
    int task_when = 0;                // what it adds: 0 someday, 1 today, 2 tomorrow
    bool task_show_done = false;
    float dp = 1.0f;                  // pixels per design pixel: the screen's density
    double use_failed_at = -100.0;    // the last time switching to a screen's mantle was refused
    std::string scroll_key;           // the place on show (screen and route), and where each was left
    std::map<std::string, float> scroll_at;

    // Notes
    char note_search[96] = {};
    std::string note_for;             // which note note_buf holds
    std::vector<char> note_buf = std::vector<char>(16384, 0);
    bool note_dirty = false;          // typed into, not yet committed
    int note_frame = -1;              // the last frame the editor was drawn
    // Hormiga Notes (phone_notes.cpp, 2026-11-30)
    int note_view = 0;                // the list: 0 all, 1 daily, 2 tasks, 3 templates
    bool note_read = false;           // the note as it reads (boxes to tick), not its source
    int note_caret = -1;              // the editor's caret, in bytes
    bool link_live = false;           // the caret is inside an open `[[`
    std::string link_typed;           // what is typed after it
    std::size_t link_start = 0;       // where that `[[` starts
    char link_search[96] = {};        // "Link to…"

    // a photo on its way from the system picker: where it goes when it lands
    std::string photo_rune, photo_field;

    // Migas (the databases)
    char new_name[64] = {};
    std::string confirm_remove;       // a path waiting for "Remove" to be pressed again
    double listed_at = -100.0;
    std::vector<hormiga::app_settings::KnownDatabase> known;
    std::string packed_for;           // the .miga last packed or opened, and its state's hash:
    std::size_t packed_hash = 0;      // an unchanged database is not packed again on a switch

    /* THE FOLDER BROWSER (phone_folders.cpp, 2026-12-04): drawn in place of the
     * Databases or Profile screen while it is open; Back closes it. */
    enum FolderMode { kFoldersClosed, kSaveHere, kOpenFrom, kPersonPut, kPersonTake };
    struct Folders {
        int mode = kFoldersClosed;
        std::filesystem::path at;               // the folder shown
        std::vector<std::pair<std::string, bool>> rows; // (name, is a folder), as read
        std::filesystem::path read_for;         // the folder `rows` is of
        double read_at = -100.0;
        char new_folder[64] = {};
        bool access = true;                     // this app may read and write shared storage
        double access_at = -100.0;              // when that was last asked
    } folders;
    int resumes_seen = -1;                      // app.resumes, when the person was last taken
    std::string person_shared;                  // the person as last put in the folder

    static void open_folders(HormigaApp& app, PhoneUi& ph, int mode);
    static bool folders_back(PhoneUi& ph);      // Back, while the browser is open
    static bool folders_page(HormigaApp& app, PhoneUi& ph); // true: it drew the screen
    static bool files_access(HormigaApp& app, PhoneUi& ph); // asked at most once a second
    static void person_sync(HormigaApp& app, PhoneUi& ph);  // the profile and the folder, each frame
    static void profile_folder(HormigaApp& app, PhoneUi& ph); // Profile's "Shared with your other apps"

    // Map (phone_map.cpp): its state is its own type, defined there
    struct MapUi;
    std::shared_ptr<MapUi> map_ui;
    // Hormiga Calendar's own face (phone/calapp.hpp, 2026-12-04)
    struct CalUi;
    std::shared_ptr<CalUi> cal_ui;

    // Antfarm
    bool farm_graph = false;          // the node graph, rather than the list
    maiz::CanvasStyle farm_style;
    bool farm_style_ready = false;

    /* One frame's shared things: the route on the current screen, and the
     * commands the screen wants dispatched after it is drawn. */
    struct Frame {
        hormiga::phone::Stack* stack = nullptr;
        std::string route;
        std::vector<std::string> out;
    };

    // ── the screens (each its own file's) ─────────────────────────────────────
    static void home(HormigaApp& app, PhoneUi& ph, Frame& f);      // phone.cpp: the gallery
    static void data(HormigaApp& app, PhoneUi& ph, Frame& f);      // phone_data.cpp
    static void detail(HormigaApp& app, PhoneUi& ph, Frame& f, const maiz::SceneNode& n);
    static void calendar(HormigaApp& app, PhoneUi& ph, Frame& f);
    static void map(HormigaApp& app, PhoneUi& ph, Frame& f);       // phone_map.cpp
    static bool map_route(HormigaApp& app, PhoneUi& ph, Frame& f); // phone_map_sheet.cpp: search, views…
    static void map_sheet(HormigaApp& app, PhoneUi& ph, Frame& f); // …and the bottom sheet
    static void map_ground(HormigaApp& app, PhoneUi& ph, ImDrawList* dl, ImVec2 p0, ImVec2 p1); // phone_map_ground.cpp
    /* Open the map on `rune`: centred on it if it is placed, or with the
     * placement pin ready for it if not (`place`). The Data detail and the
     * note editor call it: a thing and where it is are one tap apart. */
    static void map_focus(HormigaApp& app, PhoneUi& ph, const std::string& rune);
    /* Back, on the map: it closes the sheet, then stops placing or drawing,
     * and only then leaves the screen (the platform's order). True = used. */
    static bool map_back(PhoneUi& ph);
    /* Is this rune a kind that may sit on the map? */
    static bool map_placeable(const maiz::SceneNode& n);
    static void notes(HormigaApp& app, PhoneUi& ph, Frame& f);     // phone_notes.cpp
    static void pagina(HormigaApp& app, PhoneUi& ph, Frame& f);    // phone_pagina.cpp
    static void pagina_add(HormigaApp& app, PhoneUi& ph, Frame& f); // the +: a document from a template
    static void tasks(HormigaApp& app, PhoneUi& ph, Frame& f);     // phone_tasks.cpp
    /* The switches on one rune: a task, done, on the calendar, who may see it
     * (domain/tasks.hpp). The detail screen draws them; phone_tasks.cpp. */
    static void task_facets(HormigaApp& app, PhoneUi& ph, Frame& f, const maiz::SceneNode& n);
    /* A task's box, drawn before a row: true when it was ticked this frame
     * (the command is already in f.out). */
    static bool task_box(HormigaApp& app, Frame& f, const maiz::SceneNode& n);
    static void note_page(HormigaApp& app, PhoneUi& ph, Frame& f, const std::string& name);
    static void notes_add(HormigaApp& app, PhoneUi& ph, Frame& f); // the +: blank, today's, a template
    static void open_rune(Frame& f, const maiz::SceneNode& n);      // a note in the editor, else its detail
    static void set_note_text(PhoneUi& ph, const std::string& text); // the editor's text, committed this frame
    static void antfarm(HormigaApp& app, PhoneUi& ph, Frame& f);
    static void farm(HormigaApp& app, PhoneUi& ph, Frame& f);     // phone_farm.cpp: Antfarm v2
    static void settings(HormigaApp& app, PhoneUi& ph, Frame& f);
    static void profile(HormigaApp& app, PhoneUi& ph, Frame& f);
    static void migos(HormigaApp& app, PhoneUi& ph, Frame& f);     // phone_migos.cpp: the network
    static void migas(HormigaApp& app, PhoneUi& ph, Frame& f);     // phone_migas.cpp: the databases
    static void plaza(HormigaApp& app, PhoneUi& ph, Frame& f);     // phone_plaza.cpp: the square's routes; "tags"
    static void plaza_square(HormigaApp& app, PhoneUi& ph, Frame& f); // phone_square.cpp: who is around me
    static void plaza_card(HormigaApp& app, PhoneUi& ph, Frame& f, const std::string& sid); // …and one of them
    static void advanced(HormigaApp& app, PhoneUi& ph);            // phone_more.cpp: Settings > Advanced
    static void add_button(HormigaApp& app, PhoneUi& ph, Frame& f); // the screen's + (if it has one)
    /* Hormiga Calendar's whole frame: its own top bar, drawer and views in
     * place of the screens and the bar (phone/calapp.cpp). */
    static void cal_app(HormigaApp& app, PhoneUi& ph);
    /* A note being typed is committed when its editor stops being drawn (Back,
     * the bar, the Hormiga button all act BEFORE the screen draws, so the text
     * box never sees itself lose focus). Called once a frame, after the screen. */
    static void flush_note(HormigaApp& app, PhoneUi& ph);
    /* Save the database open now before anything replaces it; one never saved
     * gets a dated name in this device's databases folder (phone_migas.cpp). */
    static void keep_current(HormigaApp& app);
    /* Replace the open database (open, new, import), deferred to the start of
     * the next frame, keeping the open one first (phone_migas.cpp). */
    static void switch_database(HormigaApp& app, const std::string& label, std::function<void()> act);
};
