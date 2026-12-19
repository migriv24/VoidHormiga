/* app/tasks_app.cpp — tasks in Hormiga Calendar (2026-12-03).
 *
 * What a task IS is domain/tasks.hpp (pure): three switches (on the calendar,
 * a task, done) and one choice of who may see it (an `event` or a private
 * `task`). This is the app's half: the batches that flip them, the list the
 * Tasks screen draws, and the `task` verb, so an agent, the command bar and a
 * headless replay reach the same switches the screens do. Every change is one
 * batch through the dispatcher. */
#include "app/app_internal.hpp"
#include "domain/date_query.hpp" // today_days
#include "domain/naming.hpp"
#include "domain/notes.hpp" // day_from_days, iso, parse_iso
#include "domain/priority.hpp"
#include "domain/tasks.hpp"

#include <set>

namespace {

namespace tk = hormiga::tasks;
namespace nt = hormiga::notes;

/* EVERY TASK, INDEXED ONCE PER CHANGE: the Tasks screen asks a frame. */
struct TaskIndex {
    const maiz::SceneNode* base = nullptr;
    std::size_t count = ~std::size_t(0);
    unsigned gen = ~0u;
    std::vector<std::size_t> tasks;
};

} // namespace

std::vector<const maiz::SceneNode*> HormigaApp::task_list() const {
    static TaskIndex ix;
    if (ix.base != scene.nodes.data() || ix.count != scene.nodes.size() || ix.gen != model_gen) {
        ix = {};
        ix.base = scene.nodes.data();
        ix.count = scene.nodes.size();
        ix.gen = model_gen;
        for (std::size_t i = 0; i < scene.nodes.size(); ++i)
            if (tk::is_task(scene.nodes[i])) ix.tasks.push_back(i);
    }
    std::vector<const maiz::SceneNode*> out;
    out.reserve(ix.tasks.size());
    for (const std::size_t i : ix.tasks) out.push_back(&scene.nodes[i]);
    return out;
}

std::string HormigaApp::task_new(const std::string& title, int y, int m, int d) {
    if (scene.mantle != kDataMantle) dispatch_and_reproject(std::string("use ") + kDataMantle);
    std::string name = hormiga::naming::slug(title);
    name = name.empty() ? mint_name(tk::kGlyph) : hormiga::naming::unique(scene, name, {}, device_tag());
    std::vector<std::string> cmds = {"rune new " + std::string(tk::kGlyph) + " " + name,
                                     "tag " + name + " +type:" + tk::kGlyph + " +" + tk::kTaskTag};
    if (!title.empty()) cmds.push_back("set " + name + " title " + text_arg(title));
    if (y > 0) cmds.push_back("set " + name + " date \"" + tk::iso(y, m, d) + "\"");
    cmds.push_back(tk::set_text(name, tk::kHistory, tk::history_line(hormiga::local_stamp(), "made", title)));
    const maiz::Result r = dispatch_and_reproject(maiz::compile_commit(cmds));
    if (!r.ok) {
        toast("could not add the task: " + r.text(), true);
        return {};
    }
    return name;
}

std::string HormigaApp::task_done_batch(const maiz::SceneNode& n, bool done) const {
    const std::vector<std::string> cmds = tk::done_batch(n, done, hormiga::local_stamp()); // with its history line
    return cmds.size() == 1 ? cmds.front() : maiz::compile_commit(cmds);
}

/* A TASK BECOMES AN EVENT, OR AN EVENT A PRIVATE TASK. Void Core has no retype,
 * so the rune is rebuilt under the SAME name in one batch: removed, made again
 * as the other kind, its fields mapped (domain/tasks.hpp, convert), its tags and
 * its edges carried. The name staying is what keeps every [[link]], every `ref`
 * and every query that names it working; its frozen id is new, which is right
 * for an .ics subscriber: an event that was private before was never theirs. */
std::string HormigaApp::task_convert_batch(const maiz::SceneNode& n) const {
    if (!tk::convertible(n)) return {};
    const tk::Converted c = tk::convert(n);
    std::vector<std::string> cmds = {"rm " + n.name, "rune new " + c.glyph + " " + n.name};
    for (const auto& [k, v] : c.fields) cmds.push_back("setjson " + n.name + " " + k + " " + json_arg(v));
    std::string tags;
    for (const auto& t : c.tags) tags += " +" + t;
    cmds.push_back("tag " + n.name + tags);
    std::set<std::string> seen;
    for (const std::size_t wi : scene.wires_at(n.name)) {
        const auto& w = scene.wires[wi];
        std::string link = "link " + w.from + " " + w.to;
        if (!w.relation.empty()) link += " --relation " + w.relation;
        if (seen.insert(link).second) cmds.push_back(link);
    }
    return maiz::compile_commit(cmds);
}

/* `task new <title> [--date YYYY-MM-DD]`   a private task (someday without a date)
 * `task done|undone <name>`               tick it (a recurring task moves on); a title works too
 * `task on|off <name>`                    make any event/entry a task, or not
 * `task date <name> <YYYY-MM-DD>|none`    put it on a day, or take it off the calendar
 * `task convert <name>`                   a private task becomes an event, and back
 * `task phase <name> new|started|rethinking|done`   a task's phase (2026-12-04)
 * `task split <name> <part> [<part>...]`  smaller tasks, linked `part_of` it
 * `task list`                             open tasks, by when */
bool HormigaApp::try_task_verb(const std::string& cmd) {
    std::vector<std::string> tok = tokenize(cmd);
    if (tok.empty() && cmd.rfind("task ", 0) == 0) {
        log.push_back({"error", "task", "could not read that line (an unclosed quote, or text that is not UTF-8)"});
        return true;
    }
    if (tok.empty() || tok[0] != "task") return false;
    const char* usage = "task new <title> [--date YYYY-MM-DD] | done|undone|on|off|convert <name> | "
                        "date <name> <YYYY-MM-DD>|none | phase <name> new|started|rethinking|done | "
                        "split <name> <part>... | priority <name> top|bottom|none|above <x>|below <x> | list";
    auto fail = [&](const std::string& why) {
        log.push_back({"error", "task", why});
        return true;
    };
    if (tok.size() < 2) return fail(std::string("usage: ") + usage);
    const std::string& sub = tok[1];
    auto ran = [&](const std::string& batch, const std::string& name) {
        const maiz::Result r = dispatch_and_reproject(batch);
        if (r.ok) ed.selection = {name};
        log.push_back({r.ok ? ">" : "error", "task", r.ok ? "ok - " + name : "failed: " + r.text()});
        return true;
    };
    if (sub == "new" && tok.size() >= 3) {
        nt::Day day{};
        for (std::size_t k = 3; k + 1 < tok.size(); ++k)
            if (tok[k] == "--date" && !nt::parse_iso(tok[++k], day)) return fail("not a date: " + tok[k] + " (YYYY-MM-DD)");
        const std::string name = task_new(tok[2], day.y, day.m, day.d);
        if (!name.empty()) {
            ed.selection = {name};
            log.push_back({">", "task", "ok - " + name});
        }
        return true;
    }
    if (sub == "list") {
        const long long today = hormiga::today_days();
        std::string out;
        for (const maiz::SceneNode* n : task_list())
            if (!tk::is_done(*n))
                out += std::string(out.empty() ? "" : "; ") + tk::bucket_label(tk::bucket(*n, today)) + ": " + n->name;
        log.push_back({">", "task", out.empty() ? std::string("no open tasks") : out});
        return true;
    }
    if (tok.size() < 3) return fail(std::string("usage: ") + usage);
    /* BY NAME, OR BY TITLE: in a shared database a name carries the device's
     * tag (`buy-chairs-3fa9`), so "Buy chairs" finds it as a [[link]] does. */
    const maiz::SceneNode* n = nt::resolve(scene, tok[2], &note_titles());
    if (!n) return fail("nothing named or titled " + tok[2]);
    if (sub == "done" || sub == "undone") return ran(task_done_batch(*n, sub == "done"), n->name);
    if (sub == "on" || sub == "off") return ran(tk::set_task(n->name, sub == "on"), n->name);
    if (sub == "date" && tok.size() == 4) {
        nt::Day day{};
        if (tok[3] != "none" && !nt::parse_iso(tok[3], day)) return fail("not a date: " + tok[3] + " (YYYY-MM-DD or none)");
        return ran("set " + n->name + " date \"" + (tok[3] == "none" ? std::string() : nt::iso(day)) + "\"", n->name);
    }
    if (sub == "phase" && tok.size() == 4) {
        static const char* const keys[] = {"new", "started", "rethinking", "done"};
        for (int i = 0; i < 4; ++i)
            if (tok[3] == keys[i]) {
                const auto cmds = tk::phase_batch(*n, (tk::Phase)i, hormiga::local_stamp());
                if (cmds.empty()) {
                    log.push_back({">", "task", n->name + " is already " + tk::phase_label((tk::Phase)i)});
                    return true;
                }
                return ran(cmds.size() == 1 ? cmds.front() : maiz::compile_commit(cmds), n->name);
            }
        return fail("a phase is new, started, rethinking or done");
    }
    if (sub == "split" && tok.size() >= 4) {
        std::vector<std::pair<std::string, std::string>> parts;
        std::set<std::string> taken;
        for (std::size_t k = 3; k < tok.size(); ++k) {
            std::string name = hormiga::naming::slug(tok[k]);
            name = name.empty() ? mint_name(tk::kGlyph) : hormiga::naming::unique(scene, name, {}, device_tag());
            for (int i = 2; taken.count(name); ++i) name = hormiga::naming::slug(tok[k]) + "-" + std::to_string(i);
            taken.insert(name);
            parts.emplace_back(name, tok[k]);
        }
        return ran(maiz::compile_commit(tk::split_batch(*n, parts, hormiga::local_stamp(), hormiga::temper::field_value(*n, hormiga::naming::title_field(n->glyph).c_str()))), n->name);
    }
    if (sub == "convert") {
        if (!tk::convertible(*n)) return fail(n->name + " is a " + n->glyph + ": only an event and a task convert");
        return ran(task_convert_batch(*n), n->name);
    }
    /* PRIORITY (2026-12-18, domain/priority.hpp): the same edges Order mode
     * writes, so a script orders as a finger does. Among the open tasks, in
     * priority order: to the top or the bottom, just above or below another,
     * or out of the order (`none`: the edge removed). */
    if (sub == "priority" && tok.size() >= 4) {
        namespace pr = hormiga::priority;
        if (tok[3] == "none") {
            if (!pr::weight_of(scene, n->name)) return fail(n->name + " has no priority");
            return ran(pr::unlink_command(n->name), n->name);
        }
        std::vector<const maiz::SceneNode*> open;
        for (const maiz::SceneNode* t : task_list())
            if (!tk::is_done(*t)) open.push_back(t);
        pr::sort(scene, open);
        std::vector<std::string> names;
        for (const auto* t : open) names.push_back(t->name);
        const auto at = std::find(names.begin(), names.end(), n->name);
        if (at == names.end()) return fail(n->name + " is not an open task");
        const std::size_t from = (std::size_t)(at - names.begin());
        std::vector<std::string> rest = names;
        rest.erase(rest.begin() + (std::ptrdiff_t)from);
        std::size_t to = 0;
        if (tok[3] == "top") to = 0;
        else if (tok[3] == "bottom") to = rest.size();
        else if ((tok[3] == "above" || tok[3] == "below") && tok.size() == 5) {
            const maiz::SceneNode* other = nt::resolve(scene, tok[4], &note_titles());
            const auto o = other ? std::find(rest.begin(), rest.end(), other->name) : rest.end();
            if (o == rest.end()) return fail("no other open task named or titled " + tok[4]);
            to = (std::size_t)(o - rest.begin()) + (tok[3] == "below" ? 1 : 0);
        } else {
            return fail("task priority <name> top|bottom|none|above <other>|below <other>");
        }
        to = std::min(to, names.size() - 1);
        // already in place: numbered as it stands if it is not ordered yet, else nothing to do
        const auto cmds = to != from ? pr::move_commands(scene, names, from, to)
                          : pr::weight_of(scene, n->name) ? std::vector<std::string>{}
                                                          : pr::number_commands(scene, names);
        if (cmds.empty()) {
            log.push_back({">", "task", n->name + " is already there"});
            return true;
        }
        return ran(cmds.size() == 1 ? cmds.front() : maiz::compile_commit(cmds), n->name);
    }
    return fail(std::string("usage: ") + usage);
}
