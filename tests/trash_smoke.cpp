/* trash_smoke.cpp — the trash and a task's history, through a REAL Void Core
 * (2026-12-04, Hormiga Calendar round two).
 *
 * What matters: trashing removes the thing and leaves a receipt; restoring
 * rebuilds it byte for byte (fields with quotes, apostrophes, line breaks and a
 * trailing backslash; tags; links); a part trashed tells its whole; a taken name
 * is refused; the history survives the round trip with `trashed` and `restored`
 * added; evolving writes one batch that the core accepts. And a calendar layer
 * gives its tags to what is on it, through the maps' bestow machinery. */
#include "domain/bestow.hpp"
#include "domain/tasks.hpp"
#include "domain/trash.hpp"

#include "voidmaiz/gesture.hpp" // compile_commit
#include "voidmaiz/project.hpp"

#include <cstdio>
#include <string>
#include <vector>

static int failures = 0;
#define CHECK(cond)                                                                   \
    do {                                                                              \
        if (!(cond)) {                                                                \
            ++failures;                                                               \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);               \
        }                                                                             \
    } while (0)

namespace tk = hormiga::tasks;
namespace tr = hormiga::trash;

static maiz::Scene project(maiz::Core& core) {
    maiz::ProjectOptions po;
    po.mantle = "data";
    return maiz::project_scene(core, po);
}
static bool run(maiz::Core& core, const std::vector<std::string>& cmds) {
    for (const auto& c : cmds) {
        const auto r = core.dispatch(c);
        if (!r.ok) {
            std::printf("  refused: %s\n", c.c_str());
            return false;
        }
    }
    return true;
}
static std::string fv(const maiz::Scene& s, const std::string& rune, const char* field) {
    const maiz::SceneNode* n = s.find(rune);
    return n ? hormiga::field_value(*n, field) : std::string("<gone>");
}

int main() {
    maiz::Core core;
    core.register_glyph(R"({"glyph":"task","label":"Task","kind":"entity",)"
                        R"("fields":["title","date","details","done_at","history"]})");
    core.register_glyph(R"({"glyph":"trashed","label":"In the trash","kind":"entity",)"
                        R"("fields":["title","was","rune","trashed_at","restore","history"]})");
    core.register_glyph(R"({"glyph":"event","label":"Event","kind":"entity",)"
                        R"("fields":["title","date","history"]})");
    core.register_glyph(R"({"glyph":"calview","label":"Layer","kind":"entity",)"
                        R"("fields":["title","kind","filter","color","bestows"]})");
    core.dispatch("mantle new data");
    core.dispatch("use data");

    // a task with awkward text, a part, and a history begun
    const std::string awkward = "Call \"the\" venue's\nsecond line C:\\";
    CHECK(run(core, {"rune new task song", "tag song +type:task +task +status:started",
                     "set song title \"Make a song\"", tk::set_text("song", "details", awkward),
                     tk::set_text("song", tk::kHistory, tk::history_line("2026-12-04 10:00", "made", "Make a song"))}));
    maiz::Scene s = project(core);
    CHECK(fv(s, "song", "details") == awkward);
    CHECK(tk::history_of(*s.find("song")).size() == 1);

    // ── evolving: renamed, split in three, one batch the core accepts ──────
    {
        tk::Evolution e;
        e.title = "Make a song (EP)";
        e.note = "found it needs a band";
        e.phase = tk::Phase::Rethinking;
        e.parts = {{"melody", "Create melody"}, {"musician", "Find musician"}, {"record", "Record music"}};
        CHECK(run(core, tk::evolve_commands(*s.find("song"), "title", e, "2026-12-04 14:00")));
        s = project(core);
        CHECK(fv(s, "song", "title") == "Make a song (EP)");
        CHECK(tk::phase_of(*s.find("song")) == tk::Phase::Rethinking);
        CHECK(tk::parts_of(s, *s.find("song")).size() == 3);
        const auto h = tk::history_of(*s.find("song"));
        CHECK(h.size() == 4); // made, evolved, rethinking, split
        CHECK(h[1].what == "evolved" && h[1].detail == "Make a song -> Make a song (EP): found it needs a band");
        CHECK(h[3].what == "split" && h[3].detail == "Create melody, Find musician, Record music");
        CHECK(tk::history_of(*s.find("musician")).size() == 1);
    }

    // ── a part to the trash: gone, a receipt, and its whole remembers ─────────
    CHECK(run(core, tr::trash_commands(s, *s.find("musician"), "trashed-1", "Find musician", "2026-12-04 15:00")));
    s = project(core);
    CHECK(!s.find("musician"));
    CHECK(s.find("trashed-1") && s.find("trashed-1")->glyph == "trashed");
    CHECK(tk::parts_of(s, *s.find("song")).size() == 2);
    CHECK(tk::history_of(*s.find("song")).back().what == "dropped");
    CHECK(tr::receipts(s).size() == 1);

    // ── the whole to the trash, then back: byte for byte ─────────────────────
    const std::string before_title = fv(s, "song", "title");
    const auto before_hist = tk::history_of(*s.find("song")).size();
    CHECK(run(core, tr::trash_commands(s, *s.find("song"), "trashed-2", before_title, "2026-12-04 16:00")));
    s = project(core);
    CHECK(!s.find("song"));
    CHECK(tk::whole_of(s, *s.find("melody")) == nullptr); // its link went with it
    std::string why;
    const auto back = tr::restore_commands(s, *s.find("trashed-2"), "2026-12-04 17:00", &why);
    CHECK(!back.empty());
    CHECK(run(core, back));
    s = project(core);
    CHECK(s.find("song") && !s.find("trashed-2"));
    CHECK(fv(s, "song", "title") == before_title);
    CHECK(fv(s, "song", "details") == awkward);
    CHECK(tk::phase_of(*s.find("song")) == tk::Phase::Rethinking);
    CHECK(tk::parts_of(s, *s.find("song")).size() == 2); // the links came back
    const auto hist = tk::history_of(*s.find("song"));
    CHECK(hist.size() == before_hist + 2 && hist[hist.size() - 2].what == "trashed" && hist.back().what == "restored");

    // ── a taken name is refused, not overwritten ─────────────────────────────
    CHECK(run(core, {"rune new task musician", "tag musician +type:task", "set musician title \"Someone else\""}));
    s = project(core);
    CHECK(tr::restore_commands(s, *s.find("trashed-1"), "2026-12-04 18:00", &why).empty());
    CHECK(why.find("musician") != std::string::npos);

    // ── evolving again, dropping a part in the same batch: one history write ──
    {
        s = project(core);
        const maiz::SceneNode& song = *s.find("song");
        tk::Evolution e;
        e.phase = tk::Phase::Started;
        e.parts = {{"band", "Find a band"}};
        e.dropped = {"Record music"};
        auto cmds = tk::evolve_commands(song, "title", e, "2026-12-05 10:00");
        for (auto& t : tr::trash_commands(s, *s.find("record"), "trashed-3", "Record music", "2026-12-05 10:00", false))
            cmds.push_back(t);
        CHECK(run(core, {maiz::compile_commit(cmds)}));
        s = project(core);
        CHECK(!s.find("record") && s.find("band") && s.find("trashed-3"));
        const auto h = tk::history_of(*s.find("song"));
        CHECK(h.size() >= 4 && h.back().what == "dropped" && h.back().detail == "Record music");
        CHECK(h[h.size() - 2].what == "split" && h[h.size() - 3].what == "started");
        CHECK(tk::parts_of(s, *s.find("song")).size() == 2); // melody, band
    }

    // ── ticking writes done_at and a line, in one batch ──────────────────────
    CHECK(run(core, tk::done_batch(*s.find("melody"), true, "2026-12-05 09:30")));
    s = project(core);
    CHECK(tk::is_done(*s.find("melody")) && fv(s, "melody", "done_at") == "2026-12-05 09:30");
    CHECK(tk::history_of(*s.find("melody")).back().what == "done");

    // ── a layer gives its tags to what is on it ──────────────────────────────
    CHECK(run(core, {"rune new calview work", "set work title \"Work\"", "set work filter \"layer:work\"",
                     "set work bestows \"area:work, billable\"", "rune new event standup",
                     "tag standup +type:event +layer:work", "rune new event party", "tag party +type:event"}));
    s = project(core);
    {
        const auto* work = s.find("work");
        CHECK(hormiga::bestow::on_layer(*work, *s.find("standup")));
        CHECK(!hormiga::bestow::on_layer(*work, *s.find("party")));
        CHECK(hormiga::bestow::covers(*work, *s.find("standup")));
        CHECK(!hormiga::bestow::covers(*work, *s.find("work"))); // a layer is not on itself
        const auto given = hormiga::bestow::covering(s, *s.find("standup"));
        CHECK(given.size() == 2 && given[0].tag == "area:work" && given[1].tag == "billable");
        CHECK(hormiga::bestow::covering(s, *s.find("party")).empty());
        // a layer of every event (no filter) gives to all of them, never to a task
        CHECK(run(core, {"rune new calview all", "set all kind \"events\"", "set all bestows \"org\""}));
        s = project(core);
        CHECK(hormiga::bestow::covers(*s.find("all"), *s.find("party")));
        CHECK(!hormiga::bestow::covers(*s.find("all"), *s.find("melody")));
    }

    // ── a layer's colour is given live, never written (2026-12-07) ───────────
    CHECK(run(core, {"set work bestows \"area:work, billable, color:teal\""}));
    s = project(core);
    {
        namespace bw = hormiga::bestow;
        const auto written = bw::written_tags(*s.find("work"));
        CHECK(written.size() == 2 && written[0] == "area:work" && written[1] == "billable");
        CHECK(bw::live_only("color:teal") && !bw::live_only("billable"));
        const auto colours = bw::given_values(s, "color");
        CHECK(colours.count("standup") && colours.at("standup") == "teal"); // on the layer: coloured
        CHECK(!colours.count("party"));                                     // not on it: not
        CHECK(!tk::tagged(*s.find("standup"), "color:teal"));               // and nothing was written
        CHECK(std::string(bw::giver_noun("calview")) == "layer" && std::string(bw::receivers_phrase("calview")) == "on it");
    }

    // ── a detail cannot start another field or another moment ───────────────
    CHECK(tk::history_line("t", "evolved", "a|b\nc") == "t|evolved|a/b c");

    if (failures) {
        std::printf("%d check(s) failed\n", failures);
        return 1;
    }
    std::printf("trash_smoke: ok\n");
    return 0;
}
