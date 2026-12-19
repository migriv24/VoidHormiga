/* phone/phone_notes.cpp — Notes: the phone's, and Hormiga Notes'.
 *
 * NOTES (the author, 2026-09-25: "notes should also be a thing to add to the
 * mobile version, such that notes can be shared"). A note is the desktop's own
 * `note` rune, edited by the same commands, so a note written on the phone is
 * on every member's desktop Notes tab. Shared or private is the Antfarm's
 * private tag, exactly as on the desktop (lan-sharing.md §7): a private note
 * never leaves this phone.
 *
 * HORMIGA NOTES (2026-11-30, plans/app-split-calendar-maps-notes.md §6). The
 * author asked for something "very similar to Obsidian", whose main use "is not
 * necessarily creating new data ... but gradually linking existing data
 * together". So a note can now:
 *
 *   - LINK. `[[…]]` to any rune in the database, completed as it is typed or
 *     picked with "Link to…"; each link is a real edge (domain/notes.hpp), and
 *     the note shows what it links to and what links to it.
 *   - BE A DAY'S. "Today" opens the day's note, made from the database's daily
 *     template the first time; the Calendar shows it beside its day.
 *   - BE A TEMPLATE, and new notes start from one.
 *   - HOLD TO-DOS. `- [ ]` lines are ticked in the formatted view, and the
 *     Tasks list gathers every open one in the database.
 *
 * Everything writes through app/notes_app.cpp, the same batches the desktop's
 * Notes tab and the `note` verb use. */
#include "phone/phone_ui.hpp"

#include "domain/date_query.hpp" // today_days
#include "domain/notes.hpp"

#include <algorithm>
#include <cfloat>
#include <cstring>

using namespace hormiga::phone;
namespace nt = hormiga::notes;

namespace {

/* The Antfarm's private tag, re-read every few seconds (projecting the Antfarm
 * every frame on a phone is work for nothing). */
std::string private_tag(maiz::Core& core) {
    static std::string tag = "private";
    static double at = -100.0;
    if (ImGui::GetTime() - at > 3.0) {
        at = ImGui::GetTime();
        maiz::ProjectOptions po;
        po.mantle = kAntfarmMantle;
        const auto share = hormiga::collab::share_settings(maiz::project_scene(core, po));
        tag = share.private_tags.empty() ? std::string("private") : share.private_tags.front();
    }
    return tag;
}

bool has_tag(const maiz::SceneNode& n, const std::string& t) {
    return std::find(n.tags.begin(), n.tags.end(), t) != n.tags.end();
}

/* A note's title is its own name, else its first line (a heading reads as its
 * words); "Untitled note" when it has neither. */
std::string note_title(const maiz::SceneNode& n) {
    if (std::string named = hormiga::temper::field_value(n, "title"); !named.empty()) return named; // its own name
    std::string t = hormiga::temper::field_value(n, "text");
    const auto nl = t.find('\n');
    if (nl != std::string::npos) t.resize(nl);
    std::size_t lead = 0; // a markdown heading reads as its words
    while (lead < t.size() && t[lead] == '#') ++lead;
    if (lead && lead < t.size() && t[lead] == ' ') t.erase(0, lead + 1);
    return t.empty() ? std::string("Untitled note") : t;
}

std::string note_body(const maiz::SceneNode& n) {
    const std::string t = hormiga::temper::field_value(n, "text");
    const auto nl = t.find('\n');
    return nl == std::string::npos ? std::string() : t.substr(nl + 1);
}

/* A line as it reads: `[[a|b]]` shows b, `[[a]]` shows a. */
std::string shown_line(const std::string& line) {
    std::string out;
    std::size_t at = 0;
    for (const nt::Link& l : nt::links_in(line)) {
        out.append(line, at, l.at - at);
        out += l.shown;
        at = l.at + l.len;
    }
    out.append(line, at, std::string::npos);
    return out;
}

std::string long_day(long long days) {
    const nt::Day d = nt::day_from_days(days);
    return std::string(nt::weekday_name(d)) + ", " + std::to_string(d.d) + " " + kMonthNames[d.m - 1] + " " +
           std::to_string(d.y);
}

/* The editor's caret and the `[[` it is inside, read every frame it is active. */
int caret_callback(ImGuiInputTextCallbackData* d) {
    auto* ph = static_cast<HormigaApp::PhoneUi*>(d->UserData);
    ph->note_caret = d->CursorPos;
    std::string typed;
    std::size_t start = 0;
    ph->link_live = nt::open_link_at(std::string_view(d->Buf, (std::size_t)d->BufTextLen), (std::size_t)d->CursorPos,
                                     typed, start);
    if (ph->link_live) {
        ph->link_typed = typed;
        ph->link_start = start;
    }
    return 0;
}

} // namespace

/* Open a rune from a note: a note in the note editor, anything else in detail. */
void HormigaApp::PhoneUi::open_rune(Frame& f, const maiz::SceneNode& n) {
    f.stack->push((n.glyph == "note" ? "note:" : "detail:") + n.name);
}

void HormigaApp::PhoneUi::flush_note(HormigaApp& app, PhoneUi& ph) {
    if (!ph.note_dirty || ph.note_frame == ImGui::GetFrameCount()) return;
    ph.note_dirty = false;
    if (!app.scene.find(ph.note_for)) return; // removed meanwhile: nothing to write into
    // the text and its [[link]] edges, ONE undo frame (app/notes_app.cpp)
    app.dispatch_and_reproject(app.note_text_batch(ph.note_for, std::string(ph.note_buf.data())));
}

/* Replace the note's text in the editor's buffer and commit it this frame. */
void HormigaApp::PhoneUi::set_note_text(PhoneUi& ph, const std::string& text) {
    ph.note_buf.assign(std::max<std::size_t>(16384, text.size() + 16384), 0);
    std::memcpy(ph.note_buf.data(), text.data(), text.size());
    ph.note_dirty = true;
    ph.note_frame = -1;
}

/* ── ONE NOTE ────────────────────────────────────────────────────────────── */
void HormigaApp::PhoneUi::note_page(HormigaApp& app, PhoneUi& ph, Frame& f, const std::string& name) {
    // the note left behind is written FIRST: the write projects the scene again, so
    // a node found before it would be the old scene's (found by the release audit)
    if (ph.note_for != name) flush_note(app, ph);
    const maiz::SceneNode* n = app.scene.find(name);
    if (!n || n->glyph != "note") {
        maiz::dim_wrapped("This note was removed, here or on another device.");
        if (ImGui::Button("Back")) f.stack->pop();
        return;
    }
    const std::string priv = private_tag(app.core);
    app.ed.selection = {name}; // presence: the note on my screen
    bool write_now = false;    // a note that arrives empty is opened to be written in
    /* Back on a note after a while away, with nothing unwritten here: its
     * text may have changed meanwhile (a sync, a task ticked elsewhere), and an
     * edit to the old copy would put the old text back over it. */
    const bool returned = ph.note_for == name && !ph.note_dirty && ph.note_frame >= 0 &&
                          ph.note_frame < ImGui::GetFrameCount() - 1 &&
                          hormiga::temper::field_value(*n, "text") != ph.note_buf.data();
    if (returned) ph.note_for.clear();
    if (ph.note_for != name) { // stage its text once, then the box owns it
        write_now = hormiga::temper::field_value(*n, "text").empty();
        flush_note(app, ph);
        ph.note_for = name;
        /* The box holds the whole note and room to write: a fixed 16 KB would
         * have cut a longer note, and the first keystroke committed the cut
         * (release review, 2026-12-18). */
        const std::string& whole = hormiga::temper::field_value(*n, "text");
        ph.note_buf.assign(std::max<std::size_t>(16384, whole.size() + 16384), 0);
        std::memcpy(ph.note_buf.data(), whole.data(), whole.size());
        ph.note_dirty = false;
        ph.note_read = !write_now && !nt::tasks_in(ph.note_buf.data()).empty(); // a to-do list opens tickable
        ph.link_live = false;
        ph.note_caret = -1;
    }
    ph.note_frame = ImGui::GetFrameCount();
    const bool is_priv = has_tag(*n, priv);
    if (ImGui::Button(is_priv ? ICON_FA_LOCK "  Private" : ICON_FA_USERS "  Shared"))
        f.out.push_back("tag " + name + (is_priv ? " -" : " +") + priv);
    ImGui::SameLine();
    // WRITE or READ: the source, or the note as it reads with its boxes to tick
    if (ImGui::Button(ph.note_read ? ICON_FA_PEN "  Write" : ICON_FA_LIST_CHECK "  Read")) {
        ph.note_read = !ph.note_read;
        ph.note_frame = -1; // leaving the editor commits what was typed
    }
    ImGui::SameLine();
    maiz::presence_item(app.surfaces, app.roster, app.net_settings.show, "list:notes", n->id, maiz::Mark::Badge,
                        app.share_now && !app.share_now(*n));
    maiz::dim_wrapped(is_priv ? "Only on this device: never sent to the database's members."
                              : "Everyone this database is shared with sees it.");

    // its NAME (2026-10-05); blank, the first line stands in for it
    for (const auto& fl : n->fields)
        if (fl.key == "title") {
            ImGui::TextDisabled("Name");
            ImGui::SetNextItemWidth(-FLT_MIN);
            maiz::WidgetContext wctx{app.scene, f.out, std::string(), 0.0f};
            // clip at the content edge, so the field's own right-hand label never peeks in
            const ImVec2 wp = ImGui::GetWindowPos();
            ImGui::PushClipRect(wp, ImVec2(wp.x + ImGui::GetWindowContentRegionMax().x, wp.y + ImGui::GetWindowHeight()),
                                true);
            maiz::widget_field(wctx, app.widgets, *n, fl);
            ImGui::PopClipRect();
        }
    // ITS DAY, one tap from the calendar and back
    nt::Day day;
    if (nt::parse_iso(hormiga::temper::field_value(*n, "date"), day)) {
        const long long days = hormiga::days_from_civil(day.y, day.m, day.d);
        ImGui::TextDisabled(ICON_FA_CALENDAR_DAY "  %s", long_day(days).c_str());
        if (ph.screen != kCalendar && flavor_allows(ph.flavor, kCalendar)) {
            ImGui::SameLine();
            if (ImGui::SmallButton("Open the day")) {
                flush_note(app, ph);
                ph.day = days;
                ph.stacks[kCalendar].reset();
                ph.screen = kCalendar;
            }
        }
    }

    std::string text = ph.note_buf.data();
    if (ph.note_read) {
        /* THE NOTE AS IT READS: headings larger, `[[links]]` as their words,
         * and each `- [ ]` a box that ticks by rewriting its one line. */
        const std::vector<nt::Task> tasks = nt::tasks_in(text);
        std::size_t ti = 0, line_no = 0, at = 0;
        ImGui::Spacing();
        while (at <= text.size()) {
            std::size_t end = text.find('\n', at);
            if (end == std::string::npos) end = text.size();
            const std::string line = text.substr(at, end - at);
            while (ti < tasks.size() && tasks[ti].line < line_no) ++ti;
            if (ti < tasks.size() && tasks[ti].line == line_no) {
                const nt::Task& t = tasks[ti];
                ImGui::PushID((int)line_no);
                ImGui::Indent((float)t.indent * 4.0f * ph.dp + 1.0f);
                bool done = t.done;
                if (ImGui::Checkbox("##task", &done)) set_note_text(ph, nt::set_task(text, t.box, done));
                ImGui::SameLine();
                if (t.done) ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
                ImGui::TextWrapped("%s", shown_line(t.text).c_str());
                if (t.done) ImGui::PopStyleColor();
                ImGui::Unindent((float)t.indent * 4.0f * ph.dp + 1.0f);
                ImGui::PopID();
            } else if (!line.empty() && line[0] == '#') {
                std::size_t k = 0;
                while (k < line.size() && line[k] == '#') ++k;
                ImGui::Spacing();
                ImGui::PushFont(nullptr, ImGui::GetFontSize() * (k == 1 ? 1.35f : k == 2 ? 1.18f : 1.06f));
                ImGui::TextWrapped("%s", shown_line(nt::trim(line.substr(k))).c_str());
                ImGui::PopFont();
            } else if (nt::trim(line).empty()) {
                ImGui::Dummy(ImVec2(0, ImGui::GetFontSize() * 0.4f));
            } else {
                ImGui::TextWrapped("%s", shown_line(line).c_str());
            }
            if (end == text.size()) break;
            at = end + 1;
            ++line_no;
        }
        if (nt::trim(text).empty()) maiz::dim_wrapped("Nothing written yet. Write to start.");
    } else {
        // the text: the first line is the title, the rest is the note
        const float h = std::max(ImGui::GetFontSize() * 8.0f,
                                 ImGui::GetContentRegionAvail().y - ImGui::GetFrameHeightWithSpacing() * 7.0f);
        if (write_now) ImGui::SetKeyboardFocusHere();
        if (const std::size_t used = std::strlen(ph.note_buf.data()); used + 8192 > ph.note_buf.size())
            ph.note_buf.resize(ph.note_buf.size() * 2, 0); // keep room ahead of the writing
        if (ImGui::InputTextMultiline("##note", ph.note_buf.data(), ph.note_buf.size(), ImVec2(-FLT_MIN, h),
                                      ImGuiInputTextFlags_CallbackAlways, caret_callback, &ph))
            ph.note_dirty = true;
        maiz::text_input_kind(maiz::InputKind::Multiline);
        if (ImGui::IsItemDeactivated()) ph.note_frame = -1; // lost focus: commit now
        text = ph.note_buf.data();
    }

    /* LINK TO… : the `[[` being typed, or what is searched here. Picking puts
     * `[[Title]]` at the caret (domain/notes.hpp link_text), replacing the
     * `[[…` typed so far. */
    {
        const bool typing = !ph.note_read && ph.link_live;
        if (!typing) {
            ImGui::SetNextItemWidth(-FLT_MIN);
            ImGui::InputTextWithHint("##linksearch", ICON_FA_LINK "  Link to…  (or type [[ in the note)",
                                     ph.link_search, sizeof ph.link_search);
            maiz::text_input_kind(maiz::InputKind::Search);
        }
        const std::string q = typing ? ph.link_typed : std::string(ph.link_search);
        if (typing || q.size() >= 1) {
            int shown = 0;
            for (const auto& cand : app.scene.nodes) {
                if (cand.name == name || cand.glyph == "map") continue;
                if (!q.empty() && !search_match(cand, q) && lower(title_of(cand)).find(lower(q)) == std::string::npos)
                    continue;
                ImGui::PushID(cand.name.c_str());
                const std::string row = std::string(kind_icon(cand.glyph)) + "  " + title_of(cand);
                if (ImGui::Selectable(row.c_str(), false, 0, ImVec2(0, ImGui::GetFrameHeight()))) {
                    const std::string lt = nt::link_text(cand.name, title_of(cand), &app.note_titles());
                    std::string t = ph.note_buf.data();
                    const std::size_t caret =
                        ph.note_caret >= 0 && (std::size_t)ph.note_caret <= t.size() ? (std::size_t)ph.note_caret
                                                                                       : t.size();
                    if (typing && ph.link_start <= caret) {
                        t.replace(ph.link_start, caret - ph.link_start, lt);
                    } else {
                        const bool space = caret > 0 && t[caret - 1] != ' ' && t[caret - 1] != '\n';
                        t.insert(caret, (space ? " " : "") + lt);
                    }
                    set_note_text(ph, t);
                    ph.link_live = false;
                    ph.link_search[0] = 0;
                    ImGui::PopID();
                    break;
                }
                ImGui::SameLine();
                ImGui::TextDisabled("%s", kind_label(cand.glyph).c_str());
                ImGui::PopID();
                if (++shown >= 6) break;
            }
            if (!shown) ImGui::TextDisabled("Nothing in the database is called that.");
        }
    }

    // ── LINKS, AND WHAT LINKS HERE ──────────────────────────────────────────
    const std::vector<nt::Link> links = nt::links_in(text);
    if (!links.empty()) {
        ImGui::SeparatorText("Links");
        std::set<std::string> seen;
        for (const nt::Link& l : links) {
            if (!seen.insert(l.target).second) continue;
            ImGui::PushID(l.target.c_str());
            if (const maiz::SceneNode* t = nt::resolve(app.scene, l.target, &app.note_titles())) {
                const std::string row = std::string(kind_icon(t->glyph)) + "  " + title_of(*t);
                if (ImGui::Selectable(row.c_str(), false, 0, ImVec2(0, ImGui::GetFrameHeight()))) {
                    // the route first: the flush dispatches, the scene is projected again, and `t` dies with it
                    const std::string to = (t->glyph == "note" ? "note:" : "detail:") + t->name;
                    flush_note(app, ph);
                    f.stack->push(to);
                    ImGui::PopID();
                    return; // the note (`n`) is the old scene's too
                }
            } else {
                /* NOT YET A RUNE: Obsidian's "click to create". The new note is
                 * named after the link's slug, so the link finds it, and the
                 * note's text is committed again so the edge lands too. */
                const std::string row = ICON_FA_PLUS "  Create note \"" + l.target + "\"";
                ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
                const bool make = ImGui::Selectable(row.c_str(), false, 0, ImVec2(0, ImGui::GetFrameHeight()));
                ImGui::PopStyleColor();
                if (make) {
                    flush_note(app, ph);
                    const std::string me = name, body = text; // `n` dies with the next dispatch
                    const std::string made = app.note_new(l.target, "");
                    ImGui::PopID();
                    if (!made.empty()) {
                        app.dispatch_and_reproject(app.note_text_batch(me, body));
                        f.stack->push("note:" + made);
                    }
                    return;
                }
            }
            ImGui::PopID();
        }
    }
    const std::vector<nt::Backlink> back = nt::backlinks(app.scene, name);
    ImGui::SeparatorText("Linked here");
    if (back.empty()) maiz::dim_wrapped("Nothing links to this note yet.");
    for (const nt::Backlink& b : back) {
        const maiz::SceneNode* from = app.scene.find(b.from);
        if (!from) continue;
        ImGui::PushID(b.from.c_str());
        const std::string row = std::string(kind_icon(from->glyph)) + "  " + title_of(*from);
        if (ImGui::Selectable(row.c_str(), false, 0, ImVec2(0, ImGui::GetFrameHeight()))) {
            const std::string to = (from->glyph == "note" ? "note:" : "detail:") + from->name; // before the flush frees it
            flush_note(app, ph);
            f.stack->push(to);
            ImGui::PopID();
            return; // `from` and `back` belong to the scene the flush replaced
        }
        if (b.relation != nt::kMentions) {
            ImGui::SameLine();
            ImGui::TextDisabled("%s", b.relation.c_str());
        }
        ImGui::PopID();
    }

    ImGui::SeparatorText("Tags");
    app.draw_tag_editor(*n, f.out);
    // A TEMPLATE: new notes can start from it; tagged `daily` too, every day's does
    {
        bool tpl = nt::is_template(*n);
        if (ImGui::Checkbox("New notes can start from this (a template)", &tpl))
            f.out.push_back("tag " + name + (tpl ? " +" : " -") + nt::kTemplateTag);
        if (tpl) {
            bool daily = nt::is_daily_template(*n);
            if (ImGui::Checkbox("Each day's note starts from this", &daily))
                f.out.push_back("tag " + name + (daily ? " +" : " -") + nt::kDailyTag);
            maiz::dim_wrapped("{{date}}, {{weekday}}, {{title}} and {{time}} are filled in when a note is made "
                              "from it.");
        }
    }
    // a note may be ABOUT A PLACE (2026-10-04): it sits on the map, and the
    // map's sheet lists the notes near what was tapped
    if (flavor_allows(ph.flavor, kMap)) {
        ImGui::SeparatorText("Place");
        if (ph.screen != kMap) {
            const bool placed = !hormiga::temper::field_value(*n, "geo").empty();
            if (ImGui::Button(placed ? ICON_FA_MAP_LOCATION_DOT "  Show on the map" : ICON_FA_MAP_PIN "  Pin to a place",
                              ImVec2(-FLT_MIN, 0))) {
                flush_note(app, ph);
                map_focus(app, ph, name);
            }
        } else {
            maiz::dim_wrapped(hormiga::temper::field_value(*n, "geo").empty() ? "Not on the map."
                                                                             : "On the map. Back returns to it.");
        }
    }
    ImGui::Spacing();
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.72f, 0.22f, 0.20f, 1.0f));
    if (ImGui::Button(ICON_FA_TRASH "  Delete note", ImVec2(-FLT_MIN, 0))) {
        ph.note_dirty = false;
        f.out.push_back("rm " + name);
        maiz::show_snackbar(ph.snack, "Deleted " + note_title(*n), "UNDO");
        f.stack->pop();
    }
    ImGui::PopStyleColor();
}

/* ── NOTES: the list, its views, and one note ───────────────────────────── */
void HormigaApp::PhoneUi::notes(HormigaApp& app, PhoneUi& ph, Frame& f) {
    if (f.route.rfind("note:", 0) == 0) {
        note_page(app, ph, f, f.route.substr(5));
        return;
    }
    const float dp = ph.dp;
    const std::string priv = private_tag(app.core);
    app.ed.selection.clear();

    // TODAY: the day's note, made from the daily template the first time
    const long long today = hormiga::today_days();
    if (ImGui::Button(ICON_FA_CALENDAR_DAY "  Today's note", ImVec2(-FLT_MIN, 0))) {
        const nt::Day d = nt::day_from_days(today);
        const std::string made = app.note_daily(d.y, d.m, d.d, true);
        if (!made.empty()) f.stack->push("note:" + made);
        return;
    }
    ImGui::SetNextItemWidth(-FLT_MIN);
    ImGui::InputTextWithHint("##nsearch", ICON_FA_MAGNIFYING_GLASS "  Search notes", ph.note_search,
                             sizeof ph.note_search);
    maiz::text_input_kind(maiz::InputKind::Search);
    // the views: every note, the days', the open to-dos, the templates
    static const char* kViews[] = {"All", "Daily", "Tasks", "Templates"};
    for (int i = 0; i < 4; ++i) {
        if (i) ImGui::SameLine();
        const bool on = ph.note_view == i;
        if (on) ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
        if (ImGui::Button(kViews[i])) ph.note_view = i;
        if (on) ImGui::PopStyleColor();
    }
    const std::string q = lower(ph.note_search);
    auto matches = [&](const maiz::SceneNode& n) {
        return n.glyph == "note" && (q.empty() || search_match(n, ph.note_search) ||
                                     lower(hormiga::temper::field_value(n, "text")).find(q) != std::string::npos);
    };

    if (ph.note_view == 2) { // TASKS: every open to-do, under its note
        int open = 0;
        for (const auto& n : app.scene.nodes) {
            if (!matches(n) || nt::is_template(n)) continue;
            // the note being edited has its newest text in the editor, not the rune yet
            const std::string text =
                n.name == ph.note_for ? std::string(ph.note_buf.data()) : hormiga::temper::field_value(n, "text");
            const std::vector<nt::Task> tasks = nt::tasks_in(text);
            bool header = false;
            for (const nt::Task& t : tasks) {
                if (t.done || t.text.empty()) continue; // a template's blank `- [ ]` is a place to write, not a to-do
                if (!header) {
                    header = true;
                    ImGui::PushID(n.name.c_str());
                    if (ImGui::Selectable((ICON_FA_NOTE_STICKY "  " + note_title(n)).c_str())) {
                        ImGui::PopID();
                        f.stack->push("note:" + n.name);
                        return;
                    }
                    ImGui::PopID();
                }
                ImGui::PushID((n.name + "#" + std::to_string(t.box)).c_str());
                bool done = false;
                if (ImGui::Checkbox("##t", &done)) {
                    const std::string next = nt::set_task(text, t.box, true);
                    if (n.name == ph.note_for) set_note_text(ph, next);
                    else f.out.push_back(app.note_text_batch(n.name, next));
                }
                ImGui::SameLine();
                ImGui::TextWrapped("%s", shown_line(t.text).c_str());
                ImGui::PopID();
                ++open;
            }
        }
        if (!open) maiz::dim_wrapped("No open to-dos. A line that starts with \"- [ ] \" in any note is one.");
        return;
    }

    std::vector<const maiz::SceneNode*> rows;
    for (const auto& n : app.scene.nodes) {
        if (!matches(n)) continue;
        if (ph.note_view == 1 && !nt::is_daily(n)) continue;
        if (ph.note_view == 3 && !nt::is_template(n)) continue;
        rows.push_back(&n);
    }
    if (ph.note_view == 1) // the days', newest first
        std::sort(rows.begin(), rows.end(), [](const maiz::SceneNode* a, const maiz::SceneNode* b) {
            return hormiga::temper::field_value(*a, "date") > hormiga::temper::field_value(*b, "date");
        });
    else
        std::sort(rows.begin(), rows.end(), [](const maiz::SceneNode* a, const maiz::SceneNode* b) {
            return lower(note_title(*a)) < lower(note_title(*b));
        });
    if (rows.empty())
        maiz::dim_wrapped(!q.empty()          ? "No note matches."
                          : ph.note_view == 1 ? "No daily notes yet. \"Today's note\" starts one."
                          : ph.note_view == 3 ? "No templates yet. Any note becomes one with \"New notes can start "
                                                "from this\", at the bottom of the note."
                                              : "No notes yet. Write one with +: it is shared with everyone in this "
                                                "database unless you make it private.");
    const float card_h = 84.0f * dp, pad = 12.0f * dp;
    for (const maiz::SceneNode* n : rows) {
        ImGui::PushID(n->name.c_str());
        const bool tapped = ImGui::InvisibleButton("##card", ImVec2(-FLT_MIN, card_h));
        const bool held = ImGui::IsItemActive();
        const ImVec2 r0 = ImGui::GetItemRectMin(), r1 = ImGui::GetItemRectMax();
        maiz::presence_item(app.surfaces, app.roster, app.net_settings.show, "list:notes", n->id, maiz::Mark::Badge,
                            app.share_now && !app.share_now(*n));
        ImGui::PopID();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(r0, r1, ImGui::GetColorU32(held ? ImGuiCol_FrameBgActive : ImGuiCol_FrameBg), 12.0f * dp);
        dl->AddRectFilled(r0, ImVec2(r0.x + 4.0f * dp, r1.y), kind_colour("note"), 12.0f * dp,
                          ImDrawFlags_RoundCornersLeft);
        const bool is_priv = has_tag(*n, priv);
        const float title_px = ImGui::GetFontSize() * 1.08f, sub_px = ImGui::GetFontSize() * 0.9f;
        // the corner says what it is: private, a template, a day's
        std::string mark = is_priv ? ICON_FA_LOCK : ICON_FA_USERS;
        if (nt::is_template(*n)) mark = ICON_FA_COPY " " + mark;
        else if (nt::is_daily(*n)) mark = ICON_FA_CALENDAR_DAY " " + mark;
        const float mark_w = ImGui::CalcTextSize(mark.c_str()).x;
        dl->PushClipRect(r0, ImVec2(r1.x - pad - mark_w - pad, r1.y), true);
        dl->AddText(ImGui::GetFont(), title_px, ImVec2(r0.x + pad * 1.4f, r0.y + pad),
                    ImGui::GetColorU32(ImGuiCol_Text), note_title(*n).c_str());
        const std::string body = shown_line(note_body(*n));
        dl->AddText(ImGui::GetFont(), sub_px, ImVec2(r0.x + pad * 1.4f, r0.y + pad + title_px + 4 * dp),
                    ImGui::GetColorU32(ImGuiCol_TextDisabled), body.c_str(), nullptr, r1.x - r0.x - pad * 3 - mark_w);
        dl->PopClipRect();
        dl->AddText(ImVec2(r1.x - pad - mark_w, r0.y + pad), ImGui::GetColorU32(ImGuiCol_TextDisabled), mark.c_str());
        if (tapped && ImGui::GetIO().MouseDragMaxDistanceSqr[0] < 36.0f * dp * dp) f.stack->push("note:" + n->name);
    }
    ImGui::Dummy(ImVec2(0, card_h)); // room under the last card for the add button
}

/* The Notes screen's +: a blank note, today's, or one from each template. */
void HormigaApp::PhoneUi::notes_add(HormigaApp& app, PhoneUi& ph, Frame& f) {
    std::vector<std::string> labels = {"Blank note", "Today's note"};
    std::vector<std::string> from;
    for (const maiz::SceneNode* t : app.note_templates()) {
        if (labels.size() >= 7) break;
        labels.push_back("From \"" + note_title(*t) + "\"");
        from.push_back(t->name);
    }
    const int pick = maiz::speed_dial("##note-add", ICON_FA_PLUS, labels, ph.dial_open);
    if (pick < 0) return;
    ph.dial_open = false;
    std::string made;
    if (pick == 0) {
        app.new_rune("note");
        if (!app.ed.selection.empty()) made = app.ed.selection.front();
    } else if (pick == 1) {
        const nt::Day d = nt::day_from_days(hormiga::today_days());
        made = app.note_daily(d.y, d.m, d.d, true);
    } else if ((std::size_t)pick - 2 < from.size()) {
        made = app.note_new("", from[(std::size_t)pick - 2]);
    }
    if (!made.empty()) f.stack->push("note:" + made);
}
