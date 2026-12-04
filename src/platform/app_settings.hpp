/* platform/app_settings.hpp — the APPLICATION's settings, on this device.
 *
 * The author, 2026-09-25: there are a database's preferences (its name, where
 * its files are: they belong to the database) and there are "a user's real
 * settings" for the application itself: updates, and "default database", which
 * as a default will be "empty database" but a user could assign a specific
 * database as the one that pops up when they open the application. This is the
 * second kind, kept in the device's own folder (platform/device_paths.hpp),
 * never in a database, and never shared with members.
 *
 * Also the recent databases File > Recent lists. */
#pragma once

#include <map>
#include <string>
#include <vector>

namespace hormiga::app_settings {

struct Settings {
    /* "" = start with an EMPTY database; otherwise a .miga opened at start.
     * A database named on the command line always wins over this. */
    std::string default_database;
    std::vector<std::string> recent; // .miga paths, most recent first
    bool migrated = false;           // the first start with this file was handled
    /* The phone's navigation bar: the screens in its four slots, left to right,
     * around the Hormiga button, by key ("data", "calendar", ...). Empty = the
     * phone's defaults. A device's choice, never a database's. */
    std::vector<std::string> phone_nav;
    /* The same, for each sibling app (Calendar, Maps, Notes; phone/flavor.hpp),
     * by its key. Apart from the full app's, so arranging the Calendar's bar
     * on a desktop never rearranges Hormiga's. */
    std::map<std::string, std::vector<std::string>> app_nav;
    /* A sibling app's own small choices on this device, by "<app>.<key>"
     * (2026-12-04: "calendar.week_start" "1", "calendar.hidden" — the layers
     * this person has switched off). A device's view, never a database's. */
    std::map<std::string, std::string> prefs;
};

/* A .miga this device knows about: in its databases folder, in the recent list,
 * or the default. What the database manager (Migas) lists. */
struct KnownDatabase {
    std::string path;
    std::string name;       // the file's stem
    long long bytes = 0;
    long long modified = 0; // seconds since 1970, 0 = unknown
    bool recent = false, is_default = false, in_folder = false;
};

/* Every .miga under `folders` (one level of subfolders, where a joined
 * database lands), plus the recent list and the default, each once, most
 * recently changed first. Missing files are left out. */
std::vector<KnownDatabase> known_databases(const std::vector<std::string>& folders);

inline constexpr std::size_t kRecentMax = 10;

Settings load();
bool save(const Settings& s);

/* Put `path` at the top of the recent list (and drop missing files from it). */
void note_recent(const std::string& path);

} // namespace hormiga::app_settings
