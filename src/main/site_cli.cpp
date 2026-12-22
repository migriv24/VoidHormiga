/* main/site_cli.cpp — see site_cli.hpp.
 *
 *   site help                                   this list
 *   site list [--json]                          the websites in this database, and where each goes
 *   site templates [--json]                     what a new site can start from
 *   site blocks [--json]                        every block a page can hold (`--describe` has their fields)
 *   site new <title> [--template <id>] [--name <mantle>]   a new website, marked as one, ready to publish
 *   site outline <site> [--json]                its pages, rows and blocks, in order
 *   site page <site> add <slug> [--title-en T] [--title-es T] [--hidden]
 *   site add <site> <block> [--page <slug>] [--row N] [--span N] [field=value ...]
 *   site move <site> <block> up|down|<page>     its row up or down the page, or the block to another page
 *   site rm <site> <block>
 *   site set <site> <rune> field=value ...      fields of a block or a page
 *   site theme <site> [key=value ...]           the site's own look (accent, bg, ink, preset, font, motion...)
 *   site mark <site>                            say it is a website (older sites did not)
 *   site check <site> [--json]                  what the recipe's checklist asks, read off the site
 *   site connect <site> [--to <web-domain>]     the Antfarm: its node, its data, its local preview, its domain
 *   site preview <site>                         build it and serve it here     (--allow-effects=farm-preview)
 *   site publish <site>                         PUBLISH it to its web domain   (--allow-effects=farm-publish)
 *
 * Every change is one batch through the session: logged, attributed to the
 * actor, one `undo`. Preview and publish are the Antfarm's effects, refused
 * until granted, exactly as `farm preview` / `farm publish` are. */
#include "main/site_cli.hpp"

#include "app/app_internal.hpp" // read_site_theme, kDataMantle
#include "app/farm_host.hpp"    // site_link, connect_site
#include "domain/glyphs_blocks.hpp" // block_palette
#include "domain/site_build.hpp"
#include "voidmaiz/gesture.hpp" // compile_commit
#include "voidmaiz/headless.hpp"
#include "voidmaiz/project.hpp"

#include "json.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>

namespace hormiga {
namespace {

using json = nlohmann::json;
namespace st = hormiga::site;

const char* kHelp =
    "site: build a website (okf/concepts/website/builder-for-everyone.md)\n"
    "  site list | templates | blocks                       read\n"
    "  site new <title> [--template <id>] [--name <mantle>] a new website, marked as one\n"
    "  site outline <site>                                  pages, rows, blocks\n"
    "  site page <site> add <slug> [--title-en T] [--title-es T] [--hidden]\n"
    "  site add <site> <block> [--page <slug>] [--row N] [--span N] [field=value ...]\n"
    "  site move <site> <block> up|down|<page>\n"
    "  site rm <site> <block>\n"
    "  site set <site> <rune> field=value ...\n"
    "  site theme <site> [key=value ...]\n"
    "  site mark <site>                                     say it is a website\n"
    "  site check <site>                                    what would look wrong\n"
    "  site connect <site> [--to <web-domain>]              wire it in the Antfarm\n"
    "  site preview <site>     --allow-effects=farm-preview   build and serve it here\n"
    "  site publish <site>     --allow-effects=farm-publish   PUBLISH it (ask the person first)\n"
    "Add --json to any read. Every change is one batch: `undo` takes it back.\n"
    "Text in a field: `set` takes it whole; _en and _es are the two languages.\n";

struct Args {
    std::vector<std::string> pos;
    std::vector<std::pair<std::string, std::string>> kv;
    std::map<std::string, std::string> opt;
    bool json = false, hidden = false;
    std::string bad;
};

Args parse(const std::vector<std::string>& tok) {
    Args a;
    for (std::size_t i = 0; i < tok.size(); ++i) {
        const std::string& t = tok[i];
        if (t == "--json") a.json = true;
        else if (t == "--hidden") a.hidden = true;
        else if (t.rfind("--", 0) == 0) {
            if (i + 1 < tok.size()) a.opt[t.substr(2)] = tok[++i];
            else a.bad = t + " needs a value";
        } else if (const auto eq = t.find('='); eq != std::string::npos && eq > 0 && !a.pos.empty())
            a.kv.emplace_back(t.substr(0, eq), t.substr(eq + 1));
        else a.pos.push_back(t);
    }
    return a;
}

std::vector<std::string> mantles(maiz::Core& core, std::string* active = nullptr) {
    std::vector<std::string> out;
    for (std::string l : core.dispatch("mantles").lines) {
        const bool act = !l.empty() && l.front() == '*';
        while (!l.empty() && (l.front() == '*' || l.front() == ' ')) l.erase(l.begin());
        if (auto p = l.find(" ("); p != std::string::npos) l.resize(p);
        while (!l.empty() && l.back() == ' ') l.pop_back();
        if (l.empty() || l == "(no mantles)") continue;
        if (act && active) *active = l;
        out.push_back(l);
    }
    return out;
}

maiz::Scene project(maiz::Core& core, const std::string& m) {
    maiz::ProjectOptions po;
    po.mantle = m;
    return maiz::project_scene(core, po);
}

int run(const maiz::HostApp& app, const std::filesystem::path& state, const std::filesystem::path& base,
        const std::vector<std::string>& tok, const std::vector<std::string>& flags) {
    const Args a = parse(tok);
    if (!a.bad.empty()) {
        std::cerr << "error: " << a.bad << "\n";
        return 2;
    }
    const std::string verb = a.pos.empty() ? "help" : a.pos[0];
    if (verb == "help") {
        std::cout << kHelp;
        return 0;
    }
    if (verb == "templates") { // needs no database
        json out = json::array();
        for (const auto& t : st::templates()) out.push_back({{"id", t.id}, {"name", t.t.name}, {"about", t.t.desc}});
        if (a.json) std::cout << out.dump(2) << "\n";
        else
            for (const auto& t : out)
                std::cout << "  " << t["id"].get<std::string>() << "  " << t["about"].get<std::string>() << "\n";
        return 0;
    }

    maiz::SessionOptions opts;
    opts.state_path = state.string();
    if (const char* ac = std::getenv("HORMIGA_ACTOR"); ac && *ac) opts.actor = ac;
    for (const auto& f : flags) {
        if (f == "--dry-run-effects") opts.effects = maiz::EffectPolicy::DryRun;
        else if (f.rfind("--allow-effects=", 0) == 0) {
            opts.effects = maiz::EffectPolicy::Allow;
            std::string list = f.substr(16) + ",", cur;
            for (char c : list)
                if (c == ',') {
                    if (!cur.empty() && cur != "all") opts.allowed_effects.push_back(cur);
                    cur.clear();
                } else cur += c;
        } else if (f == "--allow-effects") opts.effects = maiz::EffectPolicy::Allow;
        else if (f == "--no-save") opts.save_on_close = false;
        else if (f.rfind("--actor=", 0) == 0) opts.actor = f.substr(8);
    }
    maiz::Session session(app, opts);
    if (!session.start()) {
        std::cerr << "error: " << session.error() << "\n";
        return 1;
    }
    maiz::Core& core = session.core();
    std::string active;
    const std::vector<std::string> all = mantles(core, &active);
    const std::string back = active.empty() ? std::string(kDataMantle) : active;
    auto batch = [&](std::vector<std::string> cmds) -> bool {
        if (cmds.empty()) return true;
        if (cmds.front().rfind("mantle new ", 0) != 0 && cmds.front().rfind("use ", 0) != 0) return false;
        const maiz::Result r = session.batch(cmds);
        if (!r.ok) std::cerr << "error: " << r.text() << "\n";
        return r.ok;
    };
    /* The Antfarm's Documents chamber knows a site only once the chambers are
     * brought in step (the application does it every frame; a session here
     * must ask), so a site made here is publishable at once. */
    auto in_step = [&] {
        const auto cmds = farmhost::chamber_commands(core, base, {}, farmhost::this_device(false), back);
        return cmds.empty() || batch(cmds);
    };
    auto done = [&](int rc) {
        session.close();
        return rc;
    };
    auto websites = [&] {
        std::vector<std::string> out;
        for (const auto& m : all)
            if (m != kDataMantle && st::is_website(project(core, m))) out.push_back(m);
        return out;
    };

    if (verb == "blocks") {
        json out = json::array();
        for (const auto& b : block_palette())
            if (b.category != "Screen") out.push_back({{"block", b.glyph}, {"label", b.label}, {"category", b.category}});
        if (a.json) std::cout << out.dump(2) << "\n";
        else {
            std::vector<std::string> cats; // in the palette's order, each once
            for (const auto& b : out)
                if (std::find(cats.begin(), cats.end(), b["category"].get<std::string>()) == cats.end())
                    cats.push_back(b["category"].get<std::string>());
            for (const auto& cat : cats) {
                std::cout << cat << "\n";
                for (const auto& b : out)
                    if (b["category"] == cat)
                        std::cout << "  " << b["block"].get<std::string>() << "  (" << b["label"].get<std::string>() << ")\n";
            }
            std::cout << "each block's fields: voidhormiga-cli --describe\n";
        }
        return done(0);
    }
    if (verb == "list") {
        json out = json::array();
        for (const auto& m : websites()) {
            const st::Outline o = st::outline(project(core, m));
            const farmhost::SiteLink l = farmhost::site_link(core, m);
            int blocks = 0;
            for (const auto& p : o.pages) blocks += (int)p.blocks.size();
            out.push_back({{"site", m}, {"title", o.title}, {"pages", o.pages.size()}, {"blocks", blocks},
                           {"antfarm_node", l.node}, {"preview_to", l.preview_to}, {"publish_to", l.publish_to}});
        }
        if (a.json) std::cout << out.dump(2) << "\n";
        else if (out.empty()) std::cout << "no websites yet: site new <title> --template <id>  (site templates)\n";
        else
            for (const auto& s : out)
                std::cout << "  " << s["site"].get<std::string>() << "  \"" << s["title"].get<std::string>() << "\"  "
                          << s["pages"].get<std::size_t>() << " page(s), " << s["blocks"].get<int>() << " block(s); "
                          << (s["antfarm_node"] == "" ? std::string("not in the Antfarm (site connect)")
                                                      : "publishes to " + (s["publish_to"] == ""
                                                                               ? std::string("nowhere yet")
                                                                               : s["publish_to"].get<std::string>()))
                          << "\n";
        return done(0);
    }
    if (verb == "new") {
        if (a.pos.size() < 2) {
            std::cerr << "usage: site new <title> [--template <id>] [--name <mantle>]\n";
            return done(2);
        }
        const std::string title = a.pos[1];
        const auto tpls = st::templates();
        const st::Template* t = nullptr;
        if (a.opt.count("template") && a.opt.at("template") != "blank") {
            t = st::find_template(tpls, a.opt.at("template"));
            if (!t) {
                std::cerr << "no template " << a.opt.at("template") << " (site templates lists them)\n";
                return done(2);
            }
        }
        std::string m = a.opt.count("name") ? a.opt.at("name") : st::mantle_name(title);
        for (int i = 2; std::find(all.begin(), all.end(), m) != all.end(); ++i)
            m = (a.opt.count("name") ? a.opt.at("name") : st::mantle_name(title)) + "-" + std::to_string(i);
        if (!batch(st::new_site(m, title, t ? &t->t : nullptr, back)) || !in_step()) return done(1);
        std::cout << "made the website " << m << (t ? " from " + t->t.name : std::string(" (a home page)")) << "\n"
                  << "next: site outline " << m << " | site check " << m << " | site connect " << m << "\n";
        return done(0);
    }
    // ── everything below names a site ──
    if (a.pos.size() < 2) {
        std::cerr << kHelp;
        return done(2);
    }
    const std::string doc = a.pos[1];
    if (doc == kDataMantle || std::find(all.begin(), all.end(), doc) == all.end()) {
        std::cerr << "no website called " << doc << " (site list)\n";
        return done(2);
    }
    const maiz::Scene ds = project(core, doc);
    auto in_doc = [&](std::vector<std::string> cmds) {
        if (cmds.empty()) return false;
        cmds.insert(cmds.begin(), "use " + doc);
        if (back != doc) cmds.push_back("use " + back);
        return batch(cmds);
    };
    auto changed = [&](bool ok, const std::string& what) {
        if (ok) std::cout << what << "\n";
        return done(ok ? 0 : 1);
    };

    if (verb == "outline") {
        const st::Outline o = st::outline(ds);
        json pages = json::array();
        for (const auto& p : o.pages) {
            json blocks = json::array();
            for (const auto& b : p.blocks)
                blocks.push_back({{"name", b.name}, {"block", b.glyph}, {"row", b.row}, {"col", b.col}, {"span", b.span},
                                  {"says", b.label}});
            pages.push_back({{"page", p.name}, {"slug", p.slug}, {"title", p.title}, {"order", p.order},
                             {"in_nav", p.in_nav}, {"home", p.home}, {"blocks", blocks}});
        }
        json nowhere = json::array();
        for (const auto& b : o.nowhere) nowhere.push_back(b.name);
        if (a.json) {
            std::cout << json{{"site", doc}, {"title", o.title}, {"website", o.website}, {"pages", pages},
                              {"on_no_page", nowhere}}
                             .dump(2)
                      << "\n";
            return done(0);
        }
        std::cout << doc << "  \"" << o.title << "\"" << (o.website ? "" : "  (not marked a website: site mark)") << "\n";
        for (const auto& p : o.pages) {
            std::cout << "  page " << (p.slug.empty() ? "(home)" : p.slug) << "  \"" << p.title << "\""
                      << (p.home ? "  home" : "") << (p.in_nav ? "" : "  hidden from the menu") << "\n";
            int row = -1;
            for (const auto& b : p.blocks) {
                if (b.row != row) std::cout << "    row " << (row = b.row) << "\n";
                std::cout << "      " << b.name << "  " << b.glyph << (b.span ? "  span " + std::to_string(b.span) : "")
                          << (b.label.empty() ? "" : "  \"" + b.label + "\"") << "\n";
            }
        }
        for (const auto& b : o.nowhere) std::cout << "  on no page: " << b.name << " (" << b.glyph << ")\n";
        return done(0);
    }
    if (verb == "check") {
        const auto f = st::check(ds);
        if (a.json) {
            json out = json::array();
            for (const auto& x : f) out.push_back({{"level", x.level}, {"where", x.where}, {"what", x.text}});
            std::cout << out.dump(2) << "\n";
        } else {
            for (const auto& x : f)
                std::cout << "  [" << x.level << "] " << (x.where.empty() ? "" : x.where + ": ") << x.text << "\n";
            std::cout << (f.empty() ? "  nothing found. " : "  ")
                      << "Then render it and LOOK: site preview " << doc
                      << " (people need clearance:public to appear; the render log says who was left out)\n";
        }
        int warns = 0;
        for (const auto& x : f) warns += x.level == "warn";
        return done(warns ? 1 : 0);
    }
    if (verb == "mark") return changed(in_doc(st::mark_website(ds)) || st::mark_website(ds).empty(), doc + " is a website");
    if (verb == "page") {
        if (a.pos.size() < 4 || a.pos[2] != "add") {
            std::cerr << "usage: site page <site> add <slug> [--title-en T] [--title-es T] [--hidden]\n";
            return done(2);
        }
        const auto get = [&](const char* k) { return a.opt.count(k) ? a.opt.at(k) : std::string(); };
        const auto cmds = st::add_page(ds, a.pos[3], get("title-en"), get("title-es"), -1, !a.hidden);
        if (cmds.empty()) {
            std::cerr << "there is already a page " << a.pos[3] << " (or the slug is empty)\n";
            return done(1);
        }
        return changed(in_doc(cmds), "added the page " + a.pos[3]);
    }
    if (verb == "add") {
        if (a.pos.size() < 3) {
            std::cerr << "usage: site add <site> <block> [--page <slug>] [--row N] [--span N] [field=value ...]\n";
            return done(2);
        }
        const std::string glyph = a.pos[2];
        bool known = false;
        for (const auto& b : block_palette()) known = known || b.glyph == glyph;
        if (!known) {
            std::cerr << "no block called " << glyph << " (site blocks)\n";
            return done(2);
        }
        int row = -1, span = 0;
        try {
            if (a.opt.count("row")) row = std::stoi(a.opt.at("row"));
            if (a.opt.count("span")) span = std::stoi(a.opt.at("span"));
        } catch (...) {
            std::cerr << "--row and --span take numbers\n";
            return done(2);
        }
        const std::string page = a.opt.count("page") ? a.opt.at("page") : std::string();
        const auto cmds = st::add_block(ds, glyph, page, row, span, a.kv, a.opt.count("name") ? a.opt.at("name") : "");
        if (cmds.empty()) {
            std::cerr << "no page " << page << " in " << doc << " (site outline " << doc << ")\n";
            return done(1);
        }
        const std::string made = cmds.front().substr(std::string("rune new ").size() + glyph.size() + 1);
        return changed(in_doc(cmds), "added " + made);
    }
    if (verb == "move" && a.pos.size() >= 4) {
        const auto cmds = st::move_block(ds, a.pos[2], a.pos[3]);
        if (cmds.empty()) {
            std::cerr << "cannot move " << a.pos[2] << " " << a.pos[3] << " (the edge of the page, or no such block or page)\n";
            return done(1);
        }
        return changed(in_doc(cmds), "moved " + a.pos[2]);
    }
    if (verb == "rm" && a.pos.size() >= 3) {
        const maiz::SceneNode* n = ds.find(a.pos[2]);
        if (!n || n->glyph == "document") {
            std::cerr << "no block or page called " << a.pos[2] << " in " << doc << "\n";
            return done(1);
        }
        return changed(in_doc({"rm " + a.pos[2]}), "removed " + a.pos[2] + " (undo brings it back)");
    }
    if (verb == "set" && a.pos.size() >= 3) {
        if (!ds.find(a.pos[2]) || a.kv.empty()) {
            std::cerr << "usage: site set <site> <rune> field=value ...  (" << a.pos[2] << " is not in " << doc << "?)\n";
            return done(2);
        }
        std::vector<std::string> cmds;
        for (const auto& [k, v] : a.kv) cmds.push_back("set " + a.pos[2] + " " + k + " " + maiz::arg(v));
        return changed(in_doc(cmds), "set " + std::to_string(cmds.size()) + " field(s) of " + a.pos[2]);
    }
    if (verb == "theme") {
        if (a.kv.empty()) {
            const SiteTheme t = read_site_theme(core, doc);
            const json out{{"accent", t.accent}, {"accent2", t.accent2}, {"bg", t.bg},       {"ink", t.ink},
                           {"preset", t.preset}, {"font", t.font},       {"bodyfont", t.bodyfont}, {"dark", t.dark},
                           {"radius", t.radius}, {"scale", t.scale}};
            if (a.json) std::cout << out.dump(2) << "\n";
            else {
                for (auto it = out.begin(); it != out.end(); ++it) std::cout << "  " << it.key() << " = " << it.value() << "\n";
                std::cout << "set: site theme " << doc << " accent=#6b2fa0 preset=6 motion=2  "
                          << "(okf/concepts/website/themes.md)\n";
            }
            return done(0);
        }
        std::vector<std::string> cmds{"use " + back};
        for (const auto& [k, v] : a.kv) cmds.push_back("config set " + doc + ":theme." + k + " " + maiz::arg(v));
        return changed(batch(cmds), "the theme of " + doc + " is set (its own; the organization's is unchanged)");
    }
    if (verb == "connect") {
        if (!in_step()) return done(1);
        bool ok = false;
        const std::string said = farmhost::connect_site(
            core, doc, a.opt.count("to") ? a.opt.at("to") : std::string(), back,
            [&](const std::vector<std::string>& c) { return batch(c); }, ok);
        std::cout << said;
        return done(ok ? 0 : 1);
    }
    if (verb == "preview" || verb == "publish") {
        if (!in_step()) return done(1);
        if (verb == "preview" && farmhost::farm_exists(core)) { // the local domain shows THIS site (connect_site)
            bool ok = false;
            const std::string said = farmhost::connect_site(
                core, doc, "", back, [&](const std::vector<std::string>& c) { return batch(c); }, ok, false);
            if (!said.empty()) std::cerr << said;
        }
        const farmhost::SiteLink l = farmhost::site_link(core, doc);
        const std::string& to = verb == "preview" ? l.preview_to : l.publish_to;
        if (l.node.empty() || to.empty()) {
            std::cerr << doc << " has nowhere to " << verb << (l.node.empty() ? " (it is not in the Antfarm)" : "")
                      << ": site connect " << doc << (verb == "publish" ? " --to <web-domain>" : "") << "\n";
            return done(1);
        }
        const maiz::Result r = session.dispatch("effect farm-" + verb + " " + l.node);
        if (!r.ok) {
            std::cerr << r.text() << "\n";
            return done(1);
        }
        if (std::find(flags.begin(), flags.end(), "--dry-run-effects") != flags.end())
            std::cout << "rehearsed: " << l.node << " would " << verb << " to " << to << "; nothing was "
                      << (verb == "preview" ? "built" : "published") << "\n";
        return done(0);
    }
    std::cerr << kHelp;
    return done(2);
}

} // namespace

int site_cli_main(const maiz::HostApp& app, int argc, char** argv, const std::string& given_state,
                  std::filesystem::path& base, std::string& state_name) {
    /* `site` is the COMMAND only when it is the first word that is not an
     * option: `set hero target site` is a field's value, not this verb. */
    int i = 1;
    while (i < argc && std::string_view(argv[i]).rfind("--", 0) == 0) {
        const std::string_view o = argv[i];
        i += (o == "--state" || o == "--actor") ? 2 : 1;
    }
    if (i >= argc || std::string_view(argv[i]) != "site") return -1;
    {
        std::vector<std::string> tok, flags;
        for (int j = 1; j < argc; ++j) {
            const std::string a = argv[j];
            if (a.rfind("--allow-effects", 0) == 0 || a == "--dry-run-effects" || a == "--no-save") flags.push_back(a);
            else if (a == "--actor" && j + 1 < argc && j < i) flags.push_back("--actor=" + std::string(argv[++j]));
            else if (j > i) tok.push_back(a);
        }
        const std::filesystem::path s =
            given_state.empty() ? (base / "demo-org.json") : std::filesystem::path(given_state);
        if (!given_state.empty()) { // the database's folder, not the caller's (as headless.cpp does)
            std::error_code ec;
            const auto abs = std::filesystem::absolute(s, ec);
            if (!ec && !abs.parent_path().empty()) base = abs.parent_path();
        }
        state_name = s.filename().string();
        return run(app, s, base, tok, flags);
    }
}

} // namespace hormiga
