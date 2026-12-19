/* phone/phone_plaza.cpp — the Plaza screen: who I am, the tags I give, and
 * the tags given to me (2026-12-10, okf/concepts/sections/plaza.md §8).
 *
 * It is Hormiga Plaza's home and a screen of the full app (the author, Q181:
 * "the base hormiga application can do what plaza can do"). It reads the book
 * from the profile (`plaza.json`, app/plaza_device.hpp) and changes it only
 * through the commands domain/plaza.hpp makes, the same ones `voidhormiga-cli
 * plaza` runs, so a change made here and one made at the CLI are one thing.
 *
 * Its Databases and Sharing tabs are the Migas and Migos screens (the hub,
 * 2026-12-18).
 *
 * WHAT IT DOES NOT DO YET, said on the screen: nobody nearby appears (the
 * plaza's radio is not built), so a tag is given to a pin the other person
 * reads out, and it reaches them the next time they join a database this
 * device shares, which is where the book already decides their right. A tag
 * taken back stops opening anything new; what they already joined stays with
 * them until the room key rotates (AGENT-GUIDE.md, plaza §5). */
#include "phone/phone_ui.hpp"

#include "app/lan_internal.hpp"   // LanRuntime: my profile and avatar
#include "app/plaza_device.hpp"   // the book on this device
#include "platform/profile.hpp"
#include "sync/plaza_token.hpp"   // new_tag_id

#include <algorithm>
#include <cfloat>
#include <cstdio>
#include <functional>

using namespace hormiga::phone;
namespace pz = hormiga::plaza;

namespace {

struct PlazaState {
    pz::Book book;
    std::vector<std::string> dbs;  // what a grant may name here
    std::string pin;
    double loaded = -1e9;
    char new_tag[40] = {};
    std::string open;          // the tag shown open, by label
    char give_pin[96] = {};
    char give_name[40] = {};
    int grant_db = 0;          // 0 = every database; then dbs[i - 1]
    int grant_right = 2;       // index into kRights
    bool and_new = false;      // "every database" also opens the ones made later (Q190)
    std::string confirm;       // "label\npin" of a take-back being confirmed
};

PlazaState& state() {
    static PlazaState s;
    return s;
}

struct RightRow {
    pz::Right right;
    const char* name;
    const char* what;
};
const RightRow kRights[] = {
    {pz::Right::online_view, "Online view", "Read it live from a station, never a copy. Not served yet: they are turned away for now."},
    {pz::Right::view, "View", "A copy they can read. Hormiga will not pass it on for them."},
    {pz::Right::edit, "Edit", "A copy they can change. Hormiga will not pass it on for them."},
    {pz::Right::share, "Share", "Everything: they can change it and give it to others."},
};

void reload(PlazaState& s) {
    s.book = pz::load_book();
    s.dbs = pz::passable_databases();
    if (s.pin.empty()) s.pin = pz::my_pin();
    s.loaded = ImGui::GetTime();
    if (s.grant_db > (int)s.dbs.size()) s.grant_db = 0;
}

/* Make commands from the book as it is on disk now (the CLI may have changed
 * it), run them, say what happened. */
bool change(HormigaApp::PhoneUi& ph, PlazaState& s, const std::function<pz::Commands(const pz::Book&)>& make,
            const std::string& said) {
    maiz::Core core = pz::open_book();
    const pz::Commands cmds = make(pz::book_of(core));
    std::string err;
    const bool ok = pz::change_book(core, cmds, err);
    maiz::show_snackbar(ph.snack, ok ? said : err);
    reload(s);
    return ok;
}

/* A pin as sixteen coloured cells, one per byte: what a copied name and a
 * copied look cannot match (plaza §8). */
void pin_pattern(const std::string& pin, float size) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 at = ImGui::GetCursorScreenPos();
    const float cell = size / 4.0f;
    for (int i = 0; i < 16 && (std::size_t)i * 2 + 1 < pin.size(); ++i) {
        unsigned v = 0;
        std::sscanf(pin.c_str() + i * 2, "%2x", &v);
        float r, g, b;
        ImGui::ColorConvertHSVtoRGB((float)v / 256.0f, 0.55f, 0.85f, r, g, b);
        const ImVec2 p0(at.x + (i % 4) * cell, at.y + (i / 4) * cell);
        dl->AddRectFilled(p0, ImVec2(p0.x + cell - 1, p0.y + cell - 1), ImGui::ColorConvertFloat4ToU32(ImVec4(r, g, b, 1)),
                          cell * 0.2f);
    }
    ImGui::Dummy(ImVec2(size, size));
}

std::string short_pin(const std::string& pin) { return pin.size() > 8 ? pin.substr(0, 4) + " " + pin.substr(4, 4) + "..." : pin; }

std::string grant_line(const pz::Grant& g) {
    std::string where;
    if (g.databases.size() == 1 && g.databases[0] == "*") {
        where = "every database";
        if (!g.except.empty()) where += " except " + pz::join_list(g.except);
    } else {
        where = pz::join_list(g.databases);
    }
    return where + ": " + pz::right_name(g.right);
}

void me_card(HormigaApp& app, HormigaApp::PhoneUi& ph, PlazaState& s) {
    LanRuntime& rt = LanRuntime::of(app);
    const float sz = ImGui::GetFontSize() * 3.0f;
    const ImVec2 at = ImGui::GetCursorScreenPos();
    // the initial is the username's; with none yet, a plain disc (not "(no username yet)"'s bracket)
    LanRuntime::draw_avatar(app, hormiga::profile::avatar_path(rt.me).string(), rt.me.username, rt.me.color, at.x,
                            at.y, sz);
    ImGui::Dummy(ImVec2(sz, sz));
    ImGui::SameLine();
    ImGui::BeginGroup();
    ImGui::TextUnformatted(hormiga::profile::display_name(rt.me).c_str());
    if (s.pin.empty()) ImGui::TextDisabled("no key yet: open Profile once");
    else pin_pattern(s.pin, ImGui::GetFontSize() * 2.0f);
    ImGui::EndGroup();
    if (!s.pin.empty()) {
        ImGui::TextDisabled("Your pin, to read out to someone giving you a tag:");
        ImGui::TextWrapped("%s", pz::pin_for_reading(s.pin).c_str());
    }
    maiz::dim_wrapped("A name and a picture can be copied; the pin and its pattern cannot. Someone who gives you a "
                      "tag names you by this pin.");
    (void)ph;
}

void give_section(HormigaApp::PhoneUi& ph, PlazaState& s, const pz::Tag& t) {
    ImGui::TextDisabled("Give \"%s\" to someone", t.label.c_str());
    ImGui::SetNextItemWidth(-FLT_MIN);
    ImGui::InputTextWithHint("##pin", "Their pin (they read it from their Plaza)", s.give_pin, sizeof s.give_pin);
    ImGui::SetNextItemWidth(-FLT_MIN);
    ImGui::InputTextWithHint("##name", "What to call them (a note, optional)", s.give_name, sizeof s.give_name);
    const std::string pin = pz::pin_from_typed(s.give_pin);
    if (pin.empty()) {
        if (s.give_pin[0]) ImGui::TextDisabled("A pin is 32 letters and digits (0-9, a-f).");
        return;
    }
    if (pin == s.pin) {
        ImGui::TextDisabled("That is your own pin.");
        return;
    }
    /* What the gift would open, before it is given (the Plaza red team: a small
     * tag can open most of a device). */
    pz::Book after = s.book;
    after.gifts.push_back({"", t.id, pin, s.give_name, pz::iso_today(), false});
    const auto opens = pz::resolve(after, pin, s.dbs);
    int strong = 0;
    for (const auto& [db, a] : opens) strong += a.right >= pz::Right::edit;
    char what[160];
    std::snprintf(what, sizeof what, "With it, their tags would open %d database(s) here, %d with edit or share.",
                  (int)opens.size(), strong);
    maiz::dim_wrapped(what);
    if (ImGui::Button(ICON_FA_TAG "  Give", ImVec2(-FLT_MIN, 0))) {
        const std::string label = t.label, name = s.give_name;
        if (change(ph, s, [&](const pz::Book& b) { return pz::give(b, label, pin, name, pz::iso_today()); },
                   "Gave \"" + label + "\" to " + (name.empty() ? short_pin(pin) : name))) {
            s.give_pin[0] = s.give_name[0] = 0;
        }
    }
}

void opens_section(HormigaApp::PhoneUi& ph, PlazaState& s, const pz::Tag& t) {
    ImGui::TextDisabled("What \"%s\" opens", t.label.c_str());
    bool any = false;
    for (const auto& g : s.book.grants) {
        if (g.tag_id != t.id) continue;
        any = true;
        ImGui::PushID(g.rune.c_str());
        ImGui::BulletText("%s", grant_line(g).c_str());
        ImGui::SameLine();
        if (ImGui::SmallButton("Close")) {
            const std::string label = t.label;
            const pz::Right r = g.right;
            change(ph, s, [&](const pz::Book& b) { return pz::ungrant(b, label, r); },
                   "\"" + label + "\" no longer opens anything with " + pz::right_name(r));
            ImGui::PopID();
            return;  // the book changed under the loop
        }
        ImGui::PopID();
    }
    if (!any) maiz::dim_wrapped("Nothing yet. A tag opens nothing until you choose what it opens.");

    // add: a database (or every one) at a right
    std::vector<std::string> names = {"Every database here"};
    for (const auto& d : s.dbs) names.push_back(d);
    ImGui::SetNextItemWidth(-FLT_MIN);
    if (ImGui::BeginCombo("##db", names[s.grant_db < (int)names.size() ? s.grant_db : 0].c_str())) {
        for (int i = 0; i < (int)names.size(); ++i)
            if (ImGui::Selectable(names[i].c_str(), i == s.grant_db)) s.grant_db = i;
        ImGui::EndCombo();
    }
    ImGui::SetNextItemWidth(-FLT_MIN);
    if (ImGui::BeginCombo("##right", kRights[s.grant_right].name)) {
        for (int i = 0; i < 4; ++i)
            if (ImGui::Selectable(kRights[i].name, i == s.grant_right)) s.grant_right = i;
        ImGui::EndCombo();
    }
    maiz::dim_wrapped(kRights[s.grant_right].what);
    if (s.grant_db == 0) {
        ImGui::Checkbox("And any database made later", &s.and_new);
        maiz::dim_wrapped(s.and_new ? "New databases on this device will open to this tag too, until you close it."
                                    : "The databases on this device now. A new one opens to nobody until you choose.");
    }
    const bool nothing = s.grant_db == 0 && !s.and_new && s.dbs.empty();
    ImGui::BeginDisabled(nothing);
    if (ImGui::Button(ICON_FA_DOOR_OPEN "  Open it", ImVec2(-FLT_MIN, 0))) {
        const std::string label = t.label, tag_id = t.id;
        const pz::Right r = kRights[s.grant_right].right;
        const std::string db = s.grant_db == 0 ? std::string("*") : s.dbs[s.grant_db - 1];
        const bool keep_star = db == "*" && s.and_new;
        const std::vector<std::string> here = s.dbs;
        /* One grant per (tag, right), and granting again replaces its lists
         * (domain/plaza.hpp): so adding a database keeps the ones already
         * there at that right. Without "and new ones", every database is the
         * names here now (Q190, pz::freeze). */
        change(ph, s,
               [&](const pz::Book& b) {
                   std::vector<std::string> dbs, except;
                   const pz::Grant* had = nullptr;
                   for (const auto& g : b.grants)
                       if (g.tag_id == tag_id && g.right == r) had = &g;
                   const bool had_all = had && std::find(had->databases.begin(), had->databases.end(), "*") !=
                                                   had->databases.end();
                   if (keep_star) {
                       dbs = {"*"};
                       if (had_all) except = had->except;
                   } else if (had_all && db != "*") { // it already opens new ones: this one stops being an exception
                       dbs = had->databases;
                       for (const auto& e : had->except)
                           if (e != db) except.push_back(e);
                   } else { // names: what was opened before, by name, and these
                       dbs = pz::freeze({db}, {}, here);
                       if (had && !had_all)
                           for (const auto& d : had->databases)
                               if (std::find(dbs.begin(), dbs.end(), d) == dbs.end()) dbs.push_back(d);
                   }
                   return pz::grant(b, label, dbs, except, r);
               },
               "\"" + label + "\" opens " +
                   (db == "*" ? std::string(keep_star ? "every database, and new ones," : "every database here") : db) +
                   " with " + pz::right_name(r));
    }
    ImGui::EndDisabled();
    if (nothing) maiz::dim_wrapped("No database here to open yet.");
}

void holders_section(HormigaApp::PhoneUi& ph, PlazaState& s, const pz::Tag& t) {
    ImGui::TextDisabled("Who has \"%s\"", t.label.c_str());
    bool any = false;
    for (const auto& g : s.book.gifts) {
        if (g.tag_id != t.id || g.revoked) continue;
        any = true;
        ImGui::PushID(g.rune.c_str());
        pin_pattern(g.to, ImGui::GetFontSize() * 1.2f);
        ImGui::SameLine();
        ImGui::BeginGroup();
        ImGui::TextUnformatted(g.to_name.empty() ? short_pin(g.to).c_str() : g.to_name.c_str());
        ImGui::TextDisabled("since %s", g.given.c_str());
        ImGui::EndGroup();
        const std::string key = t.label + "\n" + g.to;
        if (s.confirm != key) {
            ImGui::SameLine();
            if (ImGui::SmallButton("Take back")) s.confirm = key;
        } else {
            maiz::dim_wrapped("They stop getting anything new through this tag. What they already joined stays with "
                              "them until the room key rotates.");
            if (ImGui::Button("Take it back", ImVec2(-FLT_MIN, 0))) {
                const std::string label = t.label, to = g.to;
                s.confirm.clear();
                change(ph, s, [&](const pz::Book& b) { return pz::take_back(b, label, to, pz::iso_today()); },
                       "Took \"" + label + "\" back");
                ImGui::PopID();
                return;
            }
            if (ImGui::Button("Keep it", ImVec2(-FLT_MIN, 0))) s.confirm.clear();
        }
        ImGui::PopID();
    }
    if (!any) maiz::dim_wrapped("Nobody yet.");
}

} // namespace

/* THE HUB (2026-12-18): Plaza is where a person manages their databases and
 * who they reach, so the Migas and Migos screens are its tabs rather than
 * neighbours on the bar. They are the same screens, drawn here: whatever one
 * does, the other does (the screens stay reachable for routes that name them). */
void HormigaApp::PhoneUi::plaza(HormigaApp& app, PhoneUi& ph, Frame& f) {
    int tab = ph.plaza_tab;
    if (maiz::segmented("##plaza-tab", {ICON_FA_TAGS "  People", ICON_FA_DATABASE "  Databases", ICON_FA_USERS "  Sharing"},
                        tab))
        ph.plaza_tab = tab;
    ImGui::Spacing();
    if (ph.plaza_tab == 1) return migas(app, ph, f);
    if (ph.plaza_tab == 2) return migos(app, ph, f);

    PlazaState& s = state();
    if (ImGui::GetTime() - s.loaded > 2.0) reload(s);  // the CLI or another app may have changed it

    me_card(app, ph, s);

    ImGui::SeparatorText("Tags you give");
    if (s.book.tags.empty())
        maiz::dim_wrapped("Instead of friending, you give people tags: family, club, volunteer. A tag can open "
                          "databases on this device, with the right you choose.");
    const std::vector<pz::Tag> tags = s.book.tags;  // a copy: a change below replaces the book
    for (const auto& t : tags) {
        ImGui::PushID(t.rune.c_str());
        int holders = 0, grants = 0;
        for (const auto& g : s.book.gifts) holders += g.tag_id == t.id && !g.revoked;
        for (const auto& g : s.book.grants) grants += g.tag_id == t.id;
        const bool open = s.open == t.label;
        char head[160];
        std::snprintf(head, sizeof head, "%s  %s   %d person(s), opens %d", open ? ICON_FA_CHEVRON_DOWN : ICON_FA_CHEVRON_RIGHT,
                      t.label.c_str(), holders, grants);
        if (ImGui::Selectable(head, open)) {
            s.open = open ? std::string() : t.label;
            s.confirm.clear();
        }
        if (open) {
            ImGui::Indent();
            holders_section(ph, s, t);
            ImGui::Spacing();
            opens_section(ph, s, t);
            ImGui::Spacing();
            give_section(ph, s, t);
            ImGui::Unindent();
            ImGui::Spacing();
        }
        ImGui::PopID();
    }

    ImGui::SeparatorText("A new tag");
    ImGui::SetNextItemWidth(-FLT_MIN);
    const bool go = ImGui::InputTextWithHint("##newtag", "Its name, e.g. family", s.new_tag, sizeof s.new_tag,
                                             ImGuiInputTextFlags_EnterReturnsTrue);
    if ((go || ImGui::Button(ICON_FA_PLUS "  Make the tag", ImVec2(-FLT_MIN, 0))) && s.new_tag[0]) {
        const std::string label = s.new_tag, id = hormiga::sync::plaza::new_tag_id();
        if (id.empty()) maiz::show_snackbar(ph.snack, "No randomness on this device");
        else if (change(ph, s, [&](const pz::Book& b) { return pz::new_tag(b, id, label, "", pz::iso_today()); },
                        "Made the tag \"" + label + "\"")) {
            s.open = label;
            s.new_tag[0] = 0;
        }
    }

    ImGui::SeparatorText("Given to you");
    if (s.book.given.empty()) maiz::dim_wrapped("Nobody has given you a tag yet.");
    const std::vector<pz::Given> given = s.book.given;
    for (const auto& g : given) {
        ImGui::PushID(g.rune.c_str());
        pin_pattern(g.from, ImGui::GetFontSize() * 1.2f);
        ImGui::SameLine();
        ImGui::BeginGroup();
        ImGui::Text("\"%s\"", g.label.c_str());
        ImGui::TextDisabled("from %s", g.from_name.empty() ? short_pin(g.from).c_str() : g.from_name.c_str());
        ImGui::EndGroup();
        ImGui::PopID();
    }

    ImGui::SeparatorText("How it reaches them");
    maiz::dim_wrapped("What a tag opens applies when its person joins a database this device shares: they get the "
                      "right your tags give them, never more than you hold. Finding people nearby and handing a tag "
                      "over face to face come with Plaza's radio, which is not built yet.");
}
