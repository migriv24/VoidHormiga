/* app/farm_host.hpp — what Hormiga tells Antfarm v2 about itself.
 *
 * src/antfarm/ knows nothing about Hormiga (Q92). This is the other half: the
 * chambers read from this database, the vault, the folders beside it, this
 * device. One builder, called by the CLI (`voidhormiga-cli farm …`), the desktop
 * tab and the phone, so the three can never compute a face three ways. */
#pragma once

#include "antfarm/farm_verbs.hpp"
#include "voidmaiz/canvas.hpp"
#include "voidmaiz/embed.hpp"

#include <filesystem>
#include <functional>
#include <map>
#include <cstdint>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace hormiga {
class Vault;
}

namespace hormiga::farmhost {

struct Device {
    std::string kind = "desktop"; // desktop | phone
    bool serves_local = true;     // a phone cannot serve a local address today
    std::string me;               // this profile's username
    std::vector<std::filesystem::path> also; // where else a relative file may be (beside the binary: demo-assets/)
};

/* ── THE CHAMBERS (domain/chambers.hpp) ────────────────────────────────
 * The commands that bring the Assets, Network and Documents mantles in step
 * with what exists: creating a missing chamber, registering files, this
 * device's profile, one entry per document. Empty when nothing is out of step,
 * which is what lets the GUI call it whenever it looks. `back` is the mantle
 * to leave active. */
/* What one Antfarm v2 effect did (app/farm_effects.cpp): its report, and the
 * commands that record it, for the caller to dispatch into the core it serves. */
struct Effect {
    bool ok = true;
    std::string text;
    std::vector<std::string> commands;
};

struct SelfFacts {
    std::string username, color, fingerprint, device = "desktop", platform;
    bool serves_local = true;
};
SelfFacts this_device(bool phone); // from the profile on disk: the first boot already has its fingerprint
/* This device's profile rune in the `network` mantle, and its published
 * reliability when it serves: only what changed. `with_use` puts the `use`
 * (or `mantle new`) first, for a caller that dispatches them alone (`server
 * run`, hourly); chamber_commands adds its own. */
std::vector<std::string> network_self_commands(maiz::Core& core, const SelfFacts& self, bool with_use);
std::vector<std::string> chamber_commands(maiz::Core& core, const std::filesystem::path& base,
                                          const std::vector<std::filesystem::path>& also, const SelfFacts& self,
                                          const std::string& back);

/* THE CAT SHOWCASE (the author, 2026-09-28: "use the cat database to really
 * showcase the possibilities with the antfarm now ... the cat database is all
 * local, however, that shouldn't stop our creativity"). A Cat Colony website
 * and a birthdays calendar to present, a CSV of newly arrived cats to import,
 * and a v2 colony that uses every kind of node: filters and joins, a fan-in
 * river with three reservoirs, a store that really copies, keys that honestly
 * need values, a web domain with three documents mounted, planned nodes where
 * the future goes. Writes the CSV beside the database; returns the commands. */
std::vector<std::string> showcase_commands(maiz::Core& core, const std::filesystem::path& base,
                                           const std::string& back, std::string& note);

/* v1 -> v2 (migration.md). `commands` build the `farm` mantle in one batch;
 * the lists say what mapped where, what stays in v1 and why, what was left
 * out. Key FILES cannot travel as commands: the caller seals each into this
 * device's vault under `entry` when it applies. */
struct MigratePlan {
    std::string refused;
    std::vector<std::string> commands, mapped, kept, skipped, notes;
    struct KeyFile { std::string file, entry, node; };
    std::vector<KeyFile> key_files;
};
MigratePlan migrate_plan(maiz::Core& core);
std::string migrate_report(const MigratePlan& p, bool applied);

/* Has this database MOVED to v2 (its Miga node records `migrated_from`)? Once it
 * has, v2 members stop sharing the v1 `antfarm` mantle, so a member still on
 * v1 cannot change what the others run on. */
bool migrated(maiz::Core& core);

farm::Context make_context(maiz::Core& core, const std::filesystem::path& base, const hormiga::Vault* vault,
                           const Device& dev,
                           std::function<std::string(const std::string&)> presence = {},
                           std::shared_ptr<std::shared_ptr<const maiz::Scene>> data = {}, // a shared slot for the data mantle
                           std::function<std::shared_ptr<const maiz::Scene>()> held = {}); // fills it, if the host holds one

bool farm_exists(maiz::Core& core);
maiz::Scene project_farm(maiz::Core& core); // with named wires resolved for drawing

/* The demo documents a fresh v2 Antfarm points at: the first Builder document,
 * the first calendar view, the first map view. */
farm::SeedInfo seed_info(maiz::Core& core, const std::string& website_doc, const std::string& actor,
                         const maiz::Scene* data = nullptr); // the data mantle, if the caller holds it

/* The Connections view (canvas.md §4), as rows both front-ends draw. */
struct Row {
    std::string group, name, label, state, why, line;
};
std::vector<Row> connection_rows(const farm::Graph& g, farm::Evaluator& ev);

/* What the application keeps between frames for Antfarm v2 (one member of
 * HormigaApp, so app.hpp does not grow a field per feature). */
struct UiState {
    bool convert = true; // give this database its Antfarm at the next frame's start (convert_antfarm)
    bool fresh = false;  // ...and it is a new database: the default colony, not a conversion of its seed
    bool here = false;   // this database has a `farm` mantle (refreshed on reproject)
    int view = 0;        // 0 Connections, 1 Wiring
    bool fit = true;     // fit the whole graph in view on the next Wiring frame
    bool chambers_dirty = true; // reconcile the chambers at the start of the next frame
    maiz::AddPalette palette;                // from farm::kinds(), never hand-kept
    std::map<std::string, farm::Face> faces; // per node, computed on reproject
    std::vector<Row> rows;
    std::string key_node;                    // the key whose value is being typed
    char key_buf[256] = {};
    /* THE GRANT, while a v2 preview or publish renders one document
     * (documents.md §5: the Antfarm grants, the document chooses, the seam
     * removes). Null = no grant in force (the tabs' own previews). Set: the
     * renderers see ONLY these data runes, whatever a block asks for. */
    std::shared_ptr<const std::set<std::string>> grant;
    std::string grant_doc, grant_text; double grant_at = -100.0; // the Builder's grant line, cached
    std::uint64_t grant_gen = 0;                                // ...and the model it was computed for
    // the data mantle, shared by every context of one model generation (farm_context)
    std::shared_ptr<std::shared_ptr<const maiz::Scene>> data; unsigned data_gen = ~0u;
};

/* The Builder's line for a document: what the Antfarm grants it, and who
 * narrows it ("colony-site may publish 107 of 114 data runes, narrowed by
 * public"). Empty when no v2 document node names this document. */
std::string grant_line(maiz::Core& core, const farm::Context& ctx, const std::string& document);

/* Narrow a projected data scene to a grant: runes outside it, and every wire
 * touching one, are removed. A null grant leaves the scene alone. */
void apply_grant(maiz::Scene& data, const std::set<std::string>* grant);

/* Socket colours and shapes for the canvas (types.md §1). */
std::map<std::string, maiz::PortStyle> port_styles();

/* The canvas's wire gestures, written with port NAMES and checked at the door.
 * `refused` receives the sentence when a wire is not allowed. */
maiz::WireWriter wire_writer(std::function<const maiz::Scene&()> scene,
                             std::function<void(const std::string&)> refused);

/* `farm key set` / `reveal`: the vault is the host's. Reads the value from
 * `value` (never an argument on a command line). Returns a sentence. */
std::string key_set(hormiga::Vault& vault, const std::filesystem::path& vault_file, const std::string& entry,
                    const std::string& value);

/* ── A WEBSITE AND THE ANTFARM (2026-12-22, okf/concepts/website/builder-for-everyone.md) ──
 * What Pagina's website screen and the CLI's `site` verbs show about where a
 * website document goes, and the one way both connect it. */
struct SiteLink {
    std::string node;                     // its website node; "" when the Antfarm has none for it
    std::string data_from;                // what grants it data ("" = unwired: it can see nothing)
    std::string preview_to, publish_to;   // the domains its preview and publish reach ("" = nowhere)
    std::vector<std::string> local_domains, web_domains; // every one the Antfarm has
};
SiteLink site_link(maiz::Core& core, const std::string& doc);

/* Connect website `doc`: a website node made if it has none, granted what the
 * other documents are granted (or the Data chamber), its preview wired to the
 * local domain and its publish to `web` ("" = the only web domain, if there
 * is exactly one). Every step through `farm add` / `farm plug` and their
 * checks; `apply` dispatches one batch (inside the `farm` mantle, then back to
 * `back`). Returns what was done, or why not, with `ok`. */
std::string connect_site(maiz::Core& core, const std::string& doc, const std::string& web, const std::string& back,
                         const std::function<bool(const std::vector<std::string>&)>& apply, bool& ok,
                         bool wire_publish = true); // false: only what a preview needs

} // namespace hormiga::farmhost
