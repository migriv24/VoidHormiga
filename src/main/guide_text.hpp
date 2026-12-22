/* main/guide_text.hpp — `voidhormiga-cli guide [topic]`: the map of every
 * tool an agent has, at the command line, without a session (2026-12-22).
 *
 * The author: "make sure there are also sufficient help commands and
 * documentation in the okf so agents know how to use all these tools". Each
 * family had its own usage (`farm help`, `plaza`, `--describe`, `hormiga
 * help`) and nothing said which family to reach for, or what to be careful
 * of. This is the index; AGENT-GUIDE.md is the long form, and each topic
 * names the section it shortens. Keep the two in step: a command named here
 * must exist (tests/miga_cli_e2e.sh runs `guide` for every topic). */
#pragma once

#include <string>

namespace hormiga {

inline const char* guide_topics() { return "databases, privacy, website, antfarm, plaza, changes"; }

inline const char* guide_text(const std::string& topic) {
    if (topic.empty() || topic == "all")
        return "Void Hormiga for agents: the map (AGENT-GUIDE.md is the long form; it ships beside this binary)\n"
               "\n"
               "  guide databases   find and read a person's .miga files, a piece at a time   (miga, plaza search)\n"
               "  guide privacy     what is in a database and how to handle it                 (read this first)\n"
               "  guide changes     changing a database: commands, the floor, save-back, undo  (--state X.miga)\n"
               "  guide website     building and publishing a website                          (site)\n"
               "  guide antfarm     where things go: domains, keys, hosts                      (farm)\n"
               "  guide plaza       the person's book, pins, tags, grants                      (plaza)\n"
               "\n"
               "  voidhormiga-cli --describe        every verb, block, field and effect, as JSON\n"
               "  voidhormiga-cli help              Void Core's own verbs (inside a session)\n"
               "  miga help | site help | farm help the families, each with its usage\n"
               "\n"
               "Three rules before anything else:\n"
               "  1. Never read a .miga whole (cat, an editor, a JSON parser): it can be gigabytes and it holds\n"
               "     people's private details. `miga info` first, then the section you need.\n"
               "  2. What you read stays on this machine. Do not paste it into a web page, an issue, a commit, a\n"
               "     chat with another service, or a file outside the database's folder.\n"
               "  3. A change is a command through the dispatcher (logged, undoable). If a person has the\n"
               "     database open, you may read it, not change it.\n";
    if (topic == "databases")
        return "Reading a person's databases (AGENT-GUIDE.md section 2, \"A .miga file\")\n"
               "\n"
               "  voidhormiga-cli plaza databases            the databases on this device\n"
               "  voidhormiga-cli miga info <db>             size, format, who has it open, each section and its kinds\n"
               "  voidhormiga-cli miga list <db> --kind contact --limit 20       one page; --offset N for the next\n"
               "  voidhormiga-cli miga list <db> --tag 'volunteer & !archived'   by tag expression\n"
               "  voidhormiga-cli miga list <db> --name ruiz                     by part of a card's name\n"
               "  voidhormiga-cli miga list <db> --kind event --count            only how many\n"
               "  voidhormiga-cli miga show <db> <card>      one card (private fields hidden: guide privacy)\n"
               "  voidhormiga-cli plaza search <text> [--tag] [--in a.miga,b.miga]   across every database here\n"
               "  voidhormiga-cli miga forget <db>|--all     remove this machine's index of it\n"
               "\n"
               "<db> is a path or a name from `plaza databases`. The first read of a database builds an index in\n"
               "the per-user cache (one pass over the file); later reads cost what they show. A .miga is never\n"
               "written by these. Sections are mantles: `demo-org` holds the people, events, places; each website or\n"
               "newsletter is its own; `farm` is the Antfarm (where things go). `--mantle` reads another.\n"
               "Search matches names and tags, not the words inside a field.\n";
    if (topic == "privacy")
        return "What is in a database, and how to handle it (AGENT-GUIDE.md, \"Sensitive data\";\n"
               "okf/concepts/foundation/agents-and-databases.md)\n"
               "\n"
               "A .miga is an organization's or a person's whole record: names, how to reach people, where they\n"
               "live, notes written about them, photos, who may see what. Assume all of it is private.\n"
               "\n"
               "  - Read the least that does the job: `miga info`, then counts, then one page, then one card.\n"
               "  - `miga show` hides fields by class: personal (email, phone, address, birthday, a person's\n"
               "    location) and internal (notes, a page's or a note's text). `--reveal personal` or\n"
               "    `--reveal internal` only when the task needs them. Keys, tokens, passwords: never shown.\n"
               "  - Core's `get` and `ls` inside a session print every field: prefer `miga show` for reading.\n"
               "  - Nothing you read leaves this machine: not into a web search, an issue, a commit, a message,\n"
               "    another service. Summarize with counts; name people only to the person you work for.\n"
               "  - Consent is in tags: `clearance:public` lets a website show a person, `clearance:contact` their\n"
               "    email and phone. Never add either on your own judgement: ask.\n"
               "  - Do not copy a .miga elsewhere, unpack it beside a repository, or keep exports you made.\n"
               "    `miga forget --all` removes the indexes this machine built to read them.\n"
               "  - A shared database syncs: what you change reaches every member. Say so before a change.\n"
               "  - Publishing (site publish, farm publish, deploy) is a one-way door: ask the person first.\n";
    if (topic == "changes")
        return "Changing a database (AGENT-GUIDE.md section 2)\n"
               "\n"
               "  voidhormiga-cli --state <db>.miga <command>            one command\n"
               "  voidhormiga-cli --state <db>.miga --script cmds.txt    a file of commands (--atomic: all or none)\n"
               "  voidhormiga-cli --state <db>.miga --no-save <command>  read only, even while a person has it open\n"
               "\n"
               "The CLI works on a copy of its own and saves into the .miga when the run changed something, after\n"
               "backing the .miga up (the app's backups folder, newest 10 kept). A read leaves the file untouched.\n"
               "If a person has the database open in any Hormiga app, a change is refused: read with --no-save,\n"
               "or ask them to close it. `undo` takes back the last batch. Every change is logged with --actor.\n"
               "Effects that reach outside (render, deploy, sync) need --allow-effects=<op>; --describe names each\n"
               "one's consequence.\n";
    if (topic == "website")
        return "Building a website (okf/concepts/website/builder-for-everyone.md; the recipe:\n"
               "okf/concepts/website/recipe.md). The same steps Hormiga Pagina's Websites screen takes.\n"
               "\n"
               "  site templates                         what a site can start from\n"
               "  site new 'Our Garden' --template community-hub      a site, marked as one, themed\n"
               "  site outline <site>                    pages, rows and blocks\n"
               "  site blocks                            every block (fields: --describe)\n"
               "  site page <site> add events --title-en Events --title-es Eventos\n"
               "  site add <site> event_grid --page events query='type:event AND date:future' limit=6\n"
               "  site set <site> <block> title_en='Hello' title_es='Hola'\n"
               "  site move <site> <block> up|down|<page>      site rm <site> <block>\n"
               "  site theme <site> accent=#2e6b4f preset=6 motion=1\n"
               "  site check <site>                      what would look wrong; exit 1 on a warning\n"
               "  site connect <site> [--to <web-domain>]       its place in the Antfarm\n"
               "  --allow-effects=farm-preview site preview <site>    build it and serve it here; then LOOK\n"
               "  --allow-effects=farm-publish site publish <site>    PUBLISH: ask the person first\n"
               "\n"
               "Each with --state <db>.miga. Blocks read the database (an event grid asks for its query on the\n"
               "day it is built); people appear only with clearance:public. Check a query with\n"
               "`effect query '<expr>'` before putting it in a block.\n";
    if (topic == "antfarm")
        return "The Antfarm: where the database's things go (okf/concepts/platform/antfarm/v2/cli.md)\n"
               "\n"
               "  farm                     every connection, its readiness, what it does\n"
               "  farm show <node>         one node: its ports, wires, fields\n"
               "  farm kinds               what can be added\n"
               "  farm add web-domain site-web host=github target=<owner>/<repo>    a place to publish\n"
               "  farm key add github <key-name>   then:  echo <token> | farm key set <key-name>\n"
               "  farm plug <a>.<out> <b>.<in>       checked: a wrong type is refused\n"
               "  farm check <node>        --allow-effects=farm-check    the smallest real test\n"
               "  farm preview|publish <document>    the effects site preview/publish call\n"
               "\n"
               "A key is typed on standard input and sealed in this device's vault: never an argument, never a\n"
               "field, never printed. A deploy is recorded as a `deployment` card; `farm rollback <domain>` puts\n"
               "an earlier one back (an effect, --allow-effects=farm-rollback: ask first).\n";
    if (topic == "plaza")
        return "The plaza: the person's own book (okf/concepts/sections/plaza.md; AGENT-GUIDE.md, \"Plaza\")\n"
               "\n"
               "  plaza me | pin | look | device <kind>      who this person is here\n"
               "  plaza databases                           the databases on this device\n"
               "  plaza search <text> [--tag] [--in a,b] [--limit N] [--per-db N] [--json]\n"
               "  plaza book | tags                         the tags this person gives\n"
               "  plaza give <label> <pin> --dry-run        what giving would open, said before it is done\n"
               "  plaza grant <label> <db,...|*> --right view|edit|share   what a tag opens\n"
               "  plaza access <pin>                        what the book opens to that person\n"
               "\n"
               "A pin is twelve words (or 32 hex). Giving and granting change who may see a person's data: ask\n"
               "first, and use --dry-run to show them what it would do.\n";
    return nullptr;
}

} // namespace hormiga
