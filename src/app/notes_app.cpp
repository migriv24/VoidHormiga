/* app/notes_app.cpp — notes as a workspace: links, daily notes, templates
 * (2026-11-30, plans/app-split-calendar-maps-notes.md §6).
 *
 * What a note's text means is domain/notes.hpp (pure). This is the app's half:
 * the batches that write it, the per-change index of which notes are about
 * which day, and the `note` verb, so an agent and the command bar reach the same
 * three things the Notes screens do.
 *
 * Every write is ONE batch through the dispatcher, so a note made in Hormiga
 * Notes on a phone is an ordinary edit on the desktop, in the transcript, and
 * on every member's device. */
#include "app/app_internal.hpp"
#include "domain/date_query.hpp" // days_from_civil, today_days
#include "domain/naming.hpp"
#include "domain/notes.hpp"

#include "json.hpp"

#include <ctime>
#include <unordered_map>

namespace {

namespace nt = hormiga::notes;

/* THE NOTES ABOUT EACH DAY, AND THE TEMPLATES, INDEXED ONCE PER CHANGE. The
 * calendar asks for a week of days a frame; a scan per ask would make a frame
 * O(database). Rebuilt when the model changes or the scene moves, exactly as
 * the calendar's DatedIndex is (ui/calendar.cpp). */
struct NotesIndex {
    const maiz::SceneNode* base = nullptr;
    std::size_t count = ~std::size_t(0);
    unsigned gen = ~0u;
    std::unordered_map<long long, std::vector<std::size_t>> by_day;
    std::vector<std::size_t> templates;
    nt::TitleIndex titles;
};

const NotesIndex& notes_index(const maiz::Scene& scene, unsigned model_gen) {
    static NotesIndex ix;
    if (ix.base == scene.nodes.data() && ix.count == scene.nodes.size() && ix.gen == model_gen) return ix;
    ix = {};
    ix.base = scene.nodes.data();
    ix.count = scene.nodes.size();
    ix.gen = model_gen;
    ix.titles = nt::index_titles(scene);
    for (std::size_t i = 0; i < scene.nodes.size(); ++i) {
        const auto& n = scene.nodes[i];
        if (n.glyph != "note") continue;
        if (nt::is_template(n)) {
            ix.templates.push_back(i);
            continue; // a template is about no day
        }
        nt::Day d;
        if (nt::parse_iso(hormiga::field_value(n, "date"), d))
            ix.by_day[hormiga::days_from_civil(d.y, d.m, d.d)].push_back(i);
    }
    return ix;
}

std::string clock_hhmm() {
    const std::time_t t = std::time(nullptr);
    std::tm lt{};
#ifdef _WIN32
    localtime_s(&lt, &t);
#else
    localtime_r(&t, &lt);
#endif
    char b[8];
    std::snprintf(b, sizeof b, "%02d:%02d", lt.tm_hour, lt.tm_min);
    return b;
}

} // namespace

const hormiga::notes::TitleIndex& HormigaApp::note_titles() const { return notes_index(scene, model_gen).titles; }

std::string HormigaApp::note_text_batch(const std::string& note, const std::string& text) const {
    const maiz::SceneNode* n = scene.find(note);
    const std::string old = n ? hormiga::field_value(*n, "text") : std::string();
    std::vector<std::string> cmds = {"setjson " + note + " text " + json_arg(nlohmann::json(text).dump())};
    for (auto& c : nt::link_commands(scene, note, old, text, &note_titles())) cmds.push_back(std::move(c));
    return cmds.size() == 1 ? cmds.front() : maiz::compile_commit(cmds);
}

std::vector<const maiz::SceneNode*> HormigaApp::notes_on(int y, int m, int d) const {
    const NotesIndex& ix = notes_index(scene, model_gen);
    std::vector<const maiz::SceneNode*> out;
    const auto it = ix.by_day.find(hormiga::days_from_civil(y, m, d));
    if (it == ix.by_day.end()) return out;
    for (const std::size_t i : it->second) out.push_back(&scene.nodes[i]);
    std::stable_sort(out.begin(), out.end(), [](const maiz::SceneNode* a, const maiz::SceneNode* b) {
        return nt::is_daily(*a) > nt::is_daily(*b);
    });
    return out;
}

std::vector<const maiz::SceneNode*> HormigaApp::note_templates() const {
    const NotesIndex& ix = notes_index(scene, model_gen);
    std::vector<const maiz::SceneNode*> out;
    for (const std::size_t i : ix.templates) out.push_back(&scene.nodes[i]);
    return out;
}

std::string HormigaApp::note_new(const std::string& title, const std::string& tpl, int y, int m, int d) {
    if (scene.mantle != kDataMantle) dispatch_and_reproject(std::string("use ") + kDataMantle);
    std::string name = title.empty() ? std::string() : hormiga::naming::slug(title);
    name = name.empty() ? mint_name("note") : hormiga::naming::unique(scene, name, {}, device_tag());
    const nt::Day day = y > 0 ? nt::Day{y, m, d} : nt::day_from_days(hormiga::today_days());
    std::string text;
    if (const maiz::SceneNode* t = tpl.empty() ? nullptr : scene.find(tpl))
        text = nt::fill(hormiga::field_value(*t, "text"), day, title, clock_hhmm());
    std::vector<std::string> cmds = {"rune new note " + name, "tag " + name + " +type:note"};
    if (!title.empty()) cmds.push_back("set " + name + " title " + text_arg(title));
    if (y > 0) cmds.push_back("set " + name + " date \"" + nt::iso(day) + "\"");
    if (!text.empty()) {
        cmds.push_back("setjson " + name + " text " + json_arg(nlohmann::json(text).dump()));
        for (auto& c : nt::link_commands(scene, name, "", text, &note_titles())) cmds.push_back(std::move(c));
    }
    const maiz::Result r = dispatch_and_reproject(maiz::compile_commit(cmds));
    if (!r.ok) {
        toast("could not make the note: " + r.text(), true);
        return {};
    }
    return name;
}

std::string HormigaApp::note_daily(int y, int m, int d, bool create) {
    const nt::Day day{y, m, d};
    /* FOUND BY ITS DAY, not by its name: in a shared database the name carries
     * the device's tag (`daily-2026-11-30-3fa9`), so two phones that both start
     * the day's note offline mint two names, never one (naming.hpp, Q74). The
     * day's notes are indexed, so this is O(that day's notes). The first by name
     * wins, so every device opens the same one. */
    // looked for where it would be made: another mantle's scene would miss it, and a second be made
    if (create && scene.mantle != kDataMantle) dispatch_and_reproject(std::string("use ") + kDataMantle);
    const maiz::SceneNode* found = nullptr;
    for (const maiz::SceneNode* n : notes_on(y, m, d))
        if (nt::is_daily(*n) && (!found || n->name < found->name)) found = n;
    if (found) return found->name;
    if (!create) return {};
    std::string tpl_text = nt::kDefaultDaily;
    for (const maiz::SceneNode* t : note_templates())
        if (nt::is_daily_template(*t)) {
            tpl_text = hormiga::field_value(*t, "text");
            break;
        }
    /* ITS TITLE IS "Daily 2026-11-30", whose slug IS its name's stem: a name
     * follows its title (domain/naming.hpp, stem_of), and this one then never
     * has anywhere to go. */
    const std::string title = "Daily " + nt::iso(day);
    const std::string name = hormiga::naming::unique(scene, nt::daily_name(day), {}, device_tag());
    const std::string text = nt::fill(tpl_text, day, title, clock_hhmm());
    std::vector<std::string> cmds = {"rune new note " + name,
                                     "tag " + name + " +type:note +" + nt::kDailyTag,
                                     "set " + name + " title " + text_arg(title),
                                     "set " + name + " date \"" + nt::iso(day) + "\"",
                                     "setjson " + name + " text " + json_arg(nlohmann::json(text).dump())};
    for (auto& c : nt::link_commands(scene, name, "", text, &note_titles())) cmds.push_back(std::move(c));
    // and the day it is about, as a rune the calendar shares (domain/notes.hpp, day_rune)
    for (auto& c : nt::day_rune_commands(day, scene.find(nt::day_rune(day)) != nullptr)) cmds.push_back(std::move(c));
    cmds.push_back("link " + name + " " + nt::day_rune(day) + " --relation " + nt::kOnDay);
    const maiz::Result r = dispatch_and_reproject(maiz::compile_commit(cmds));
    if (!r.ok) {
        toast("could not make the day's note: " + r.text(), true);
        return {};
    }
    return name;
}

/* `note daily [YYYY-MM-DD]`            today's (or that day's) note, made if absent
 * `note new <title> [--from <template>] [--date YYYY-MM-DD]`
 * `note text <note>|<YYYY-MM-DD> <text>`  set its text (a date: that day's note), its [[links]] with it
 * `note links <note>`                  what it links to, and what links to it */
bool HormigaApp::try_note_verb(const std::string& cmd) {
    std::vector<std::string> tok = tokenize(cmd);
    if (tok.empty() && cmd.rfind("note ", 0) == 0) { // ours, and unreadable (not UTF-8, an open quote)
        log.push_back({"error", "note", "could not read that line (an unclosed quote, or text that is not UTF-8)"});
        return true;
    }
    if (tok.empty() || tok[0] != "note") return false;
    const char* usage = "note daily [YYYY-MM-DD] | new <title> [--from <template>] [--date YYYY-MM-DD] | "
                        "text <note>|<YYYY-MM-DD> <text> | links <note>";
    if (tok.size() < 2) {
        log.push_back({"error", "note", std::string("usage: ") + usage});
        return true;
    }
    auto today = [] { return nt::day_from_days(hormiga::today_days()); };
    const std::string& sub = tok[1];
    if (sub == "daily") {
        nt::Day day = today();
        if (tok.size() > 2 && !nt::parse_iso(tok[2], day)) {
            log.push_back({"error", "note", "not a date: " + tok[2] + " (YYYY-MM-DD)"});
            return true;
        }
        const std::string name = note_daily(day.y, day.m, day.d, true);
        if (!name.empty()) {
            ed.selection = {name};
            log.push_back({">", "note", "ok - " + name});
        }
        return true;
    }
    if (sub == "new" && tok.size() >= 3) {
        std::string tpl, date;
        for (std::size_t k = 3; k + 1 < tok.size(); ++k) {
            if (tok[k] == "--from") tpl = tok[++k];
            else if (tok[k] == "--date") date = tok[++k];
        }
        nt::Day day{};
        if (!date.empty() && !nt::parse_iso(date, day)) {
            log.push_back({"error", "note", "not a date: " + date + " (YYYY-MM-DD)"});
            return true;
        }
        if (!tpl.empty() && !scene.find(tpl)) {
            log.push_back({"error", "note", "no template named " + tpl});
            return true;
        }
        const std::string name = note_new(tok[2], tpl, day.y, day.m, day.d);
        if (!name.empty()) {
            ed.selection = {name};
            log.push_back({">", "note", "ok - " + name});
        }
        return true;
    }
    if (sub == "text" && tok.size() == 4) {
        // a DATE names that day's note (its name carries a device's tag in a
        // shared database, so an agent cannot be expected to know it)
        nt::Day day;
        if (!scene.find(tok[2]) && nt::parse_iso(tok[2], day))
            if (const std::string daily = note_daily(day.y, day.m, day.d, false); !daily.empty()) tok[2] = daily;
        const maiz::SceneNode* n = scene.find(tok[2]);
        if (!n || n->glyph != "note") {
            log.push_back({"error", "note", "no note named " + tok[2]});
            return true;
        }
        const maiz::Result r = dispatch_and_reproject(note_text_batch(tok[2], tok[3]));
        log.push_back({r.ok ? ">" : "error", "note", r.ok ? "ok" : "failed: " + r.text()});
        return true;
    }
    if (sub == "links" && tok.size() == 3) {
        const maiz::SceneNode* n = scene.find(tok[2]);
        if (!n) {
            log.push_back({"error", "note", "no rune named " + tok[2]});
            return true;
        }
        std::string out;
        for (const std::size_t wi : scene.wires_at(n->name)) {
            const auto& w = scene.wires[wi];
            if (w.from == n->name) out += " ->" + w.to + "(" + w.relation + ")";
        }
        for (const auto& b : nt::backlinks(scene, n->name)) out += " <-" + b.from + "(" + b.relation + ")";
        for (const auto& l : nt::links_in(hormiga::field_value(*n, "text")))
            if (!nt::resolve(scene, l.target, &note_titles())) out += " ?" + l.target;
        log.push_back({">", "note", out.empty() ? std::string("no links") : out.substr(1)});
        return true;
    }
    log.push_back({"error", "note", std::string("usage: ") + usage});
    return true;
}
