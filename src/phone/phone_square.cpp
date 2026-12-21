/* phone/phone_square.cpp — Plaza's square: who is around me, drawn as figures
 * on a ground, me in the middle; a figure's card; and the profile's maker.
 *
 * The author (2026-12-20): "the middle button is the plaza, where it shows
 * people, not on the same network, but within bluetooth distance ... a user
 * should be able to scroll around too, their avatar is in the middle of the
 * screen. the distance of the bluetooth signal can more or less be reflected
 * on the plaza itself." And: "a server is a box ... above the avatar figure
 * should be the username." Take the Wii's Mii plaza as the feeling.
 *
 * Where everyone stands comes from app/plaza_live.hpp (Void Buzz's locate,
 * smoothed hard); this file only draws it and glides each figure to its place.
 * Nothing here is dispatched: who is around is the radio's, not the database's.
 * A tag given on a card goes through the book's commands (plaza_book.hpp), the
 * same ones the CLI runs.
 *
 * WHAT A CARD NEVER SAYS: which databases someone holds, their pin, their key
 * (plaza.md §3). The beacon does not carry them, so the card cannot show them.
 * To give a tag, the other person reads their pin aloud: they are right there. */
#include "phone/plaza_book.hpp"

#include "app/avatar_draw.hpp"
#include "app/lan_internal.hpp"
#include "app/plaza_device.hpp"
#include "app/plaza_live.hpp"
#include "platform/profile.hpp"
#include "sync/plaza_token.hpp"  // new_tag_id

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <map>

using namespace hormiga::phone;
using namespace hormiga::phone::plazabook;
namespace pz = hormiga::plaza;
namespace live = hormiga::plazalive;
namespace sq = hormiga::plaza::square;

namespace {

struct Drawn {
    float x = 0, y = 0;  // where the figure is drawn now, metres (glides to the place)
    double last = 0;     // the frame time it was last updated
};

struct SquareUi {
    float zoom = 1.0f;            // the person's own zoom, over the fit below
    float fit_m = 4.0f;           // metres from me to the edge, eased toward the farthest person
    ImVec2 pan{0, 0};             // pixels the ground is dragged by
    std::map<std::string, Drawn> drawn;
    std::map<std::string, live::Person> seen;  // the last of everyone, for a card whose person walked off
    std::map<std::string, std::string> pins;   // a session id -> the pin its person read out (this run only)
    char typed[160] = {};
    std::string typed_for;
    char tag[40] = {};
    bool tag_local = false;
    std::string why;              // the last time the radio could not start
};

SquareUi& ui() {
    static SquareUi s;
    return s;
}

const char* kind_line(sq::Kind k) {
    switch (k) {
    case sq::Kind::phone: return ICON_FA_MOBILE_SCREEN "  A phone";
    case sq::Kind::tablet: return ICON_FA_TABLET_SCREEN_BUTTON "  A tablet";
    case sq::Kind::laptop: return ICON_FA_LAPTOP "  A laptop";
    case sq::Kind::desktop: return ICON_FA_DESKTOP "  A computer";
    case sq::Kind::station: return ICON_FA_SERVER "  A station: it keeps databases for the people who use it";
    default: return ICON_FA_CIRCLE_QUESTION "  A device that did not say";
    }
}

/* Distance in words: the square is "roughly who is closer", never a ruler. */
const char* how_far(double m) {
    if (m < 1.5) return "right next to you";
    if (m < 4.0) return "a few steps away";
    if (m < 10.0) return "across the room";
    if (m < 25.0) return "further off";
    return "at the edge of hearing";
}

const char* tier_word(int t) {
    switch (t) {
    case 1: return "on now and then";
    case 2: return "on at set hours";
    case 3: return "dependable";
    case 4: return "always on";
    default: return "";
    }
}

/* A figure: a person, or a station's box. `size` is the square it fills. */
void figure(ImDrawList* dl, float x, float y, float size, const live::Person& p, float alpha) {
    if (p.card.kind == sq::Kind::station)
        hormiga::avatar::draw_station(dl, x, y, size, hormiga::avatar::rgb_u32(hormiga::avatar::shirt_rgb(p.card.look.shirt),
                                                                               (int)(255 * alpha)),
                                      p.sid);
    else hormiga::avatar::draw_person(dl, x, y, size, p.card.look, alpha);
}

std::string name_of(const live::Person& p) {
    if (p.me) return "You";
    if (!p.card.name.empty()) return p.card.name;
    return p.card_whole ? "(no name)" : "...";
}

/* A label centred over a point, on a soft pill so it reads on any ground. */
void label(ImDrawList* dl, ImVec2 c, const std::string& text, float px, ImU32 fg, ImU32 bg) {
    ImFont* font = ImGui::GetFont();
    const ImVec2 sz = font->CalcTextSizeA(px, FLT_MAX, 0, text.c_str());
    const ImVec2 p0(c.x - sz.x * 0.5f - px * 0.35f, c.y - sz.y - px * 0.15f), p1(c.x + sz.x * 0.5f + px * 0.35f, c.y + px * 0.15f);
    dl->AddRectFilled(p0, p1, bg, px * 0.5f);
    dl->AddText(font, px, ImVec2(c.x - sz.x * 0.5f, c.y - sz.y), fg, text.c_str());
}

/* The square before it is on: me, and what turning it on means. */
void off_square(HormigaApp& app, HormigaApp::PhoneUi& ph, const live::Square& s) {
    SquareUi& u = ui();
    const float dp = ph.dp;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 at = ImGui::GetCursorScreenPos();
    const float w = ImGui::GetContentRegionAvail().x, size = 120.0f * dp;
    hormiga::avatar::draw_person(dl, at.x + (w - size) * 0.5f, at.y + 10 * dp, size, live::my_look(app));
    ImGui::Dummy(ImVec2(w, size + 20 * dp));
    ImGui::PushFont(nullptr, ImGui::GetFontSize() * 1.15f);
    maiz::dim_wrapped("Who is around you?");
    ImGui::PopFont();
    maiz::dim_wrapped("The plaza shows the people near you with Hormiga, over Bluetooth: no network needed, and "
                      "nobody far away. Closer people stand closer.");
    if (!live::available(app)) {
        maiz::dim_wrapped("This device has no Bluetooth radio Hormiga can use, so it can neither see the plaza nor "
                          "be seen on it.");
        return;
    }
    ImGui::Spacing();
    if (ImGui::Button(ICON_FA_TOWER_BROADCAST "  Show me who is around", ImVec2(-FLT_MIN, 48 * dp))) {
        std::string why;
        if (!live::start(app, &why)) u.why = why;
        else u.why.clear();
    }
    if (s.asking) maiz::dim_wrapped("Waiting for you to allow Bluetooth...");
    if (!u.why.empty()) maiz::dim_wrapped(u.why.c_str());
    ImGui::Spacing();
    maiz::dim_wrapped("While it is on, anyone near you with Hormiga sees your figure, your name and what kind of "
                      "device this is, until you close the app. Never your pin, your key, or which databases "
                      "you hold.");
}

}  // namespace

/* ── THE SQUARE ───────────────────────────────────────────────────────────── */
void HormigaApp::PhoneUi::plaza_square(HormigaApp& app, PhoneUi& ph, Frame& f) {
    SquareUi& u = ui();
    const live::Square s = live::snapshot();
    if (!s.on) return off_square(app, ph, s);

    const float dp = ph.dp;
    const ImGuiIO& io = ImGui::GetIO();
    const ImVec2 p0 = ImGui::GetCursorScreenPos();
    const ImVec2 avail = ImGui::GetContentRegionAvail();
    const ImVec2 p1(p0.x + avail.x, p0.y + std::max(avail.y, 200.0f * dp));
    ImDrawList* dl = ImGui::GetWindowDrawList();

    // the ground: dragged with a finger, zoomed with the wheel or the buttons
    ImGui::SetNextItemAllowOverlap();
    ImGui::InvisibleButton("##ground", ImVec2(p1.x - p0.x, p1.y - p0.y));
    if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left, 2.0f)) {
        u.pan.x += io.MouseDelta.x;
        u.pan.y += io.MouseDelta.y;
    }
    if (ImGui::IsItemHovered() && io.MouseWheel != 0.0f)
        u.zoom = std::clamp(u.zoom * (io.MouseWheel > 0 ? 1.15f : 1.0f / 1.15f), 0.25f, 6.0f);
    const ImVec2 c((p0.x + p1.x) * 0.5f + u.pan.x, (p0.y + p1.y) * 0.5f + u.pan.y);
    /* THE SCALE FITS THE CROWD: the farthest person sits about two thirds of the
     * way to the edge, eased so a newcomer far off does not snap everyone in;
     * never closer than three metres to the edge, so two people a step apart
     * are not drawn a screen apart. */
    {
        float far = 3.0f;
        for (const auto& p : s.people) far = std::max(far, (float)p.meters * 1.5f);
        u.fit_m += (far - u.fit_m) * std::min(1.0f, io.DeltaTime * 1.5f);
    }
    const float ppm = std::min(p1.x - p0.x, p1.y - p0.y) * 0.5f / u.fit_m * u.zoom; // pixels per metre

    dl->PushClipRect(p0, p1, true);
    const bool light = app.light_mode;
    dl->AddRectFilled(p0, p1, light ? IM_COL32(226, 236, 214, 255) : IM_COL32(38, 46, 40, 255));
    // rings around me, faint: near, the room, further (no numbers: the square is not a ruler)
    for (float m : {2.0f, 6.0f, 15.0f})
        dl->AddCircle(c, m * ppm, light ? IM_COL32(120, 150, 110, 70) : IM_COL32(150, 190, 150, 50), 96, 1.5f * dp);

    // figures glide: each frame a third of the way to where the engine puts them
    const double now = ImGui::GetTime();
    std::vector<const live::Person*> order;
    for (const auto& p : s.people) {
        Drawn& d = u.drawn[p.sid];
        if (d.last == 0) d.x = (float)p.x, d.y = (float)p.y;
        const float k = 1.0f - std::pow(0.65f, std::clamp((float)((now - d.last) * 30.0), 0.0f, 30.0f));
        d.x += ((float)p.x - d.x) * k;
        d.y += ((float)p.y - d.y) * k;
        d.last = now;
        u.seen[p.sid] = p;
        order.push_back(&p);
    }
    // back to front: whoever stands lower on the screen is drawn over whoever is behind
    std::sort(order.begin(), order.end(), [&](const live::Person* a, const live::Person* b) {
        return u.drawn[a->sid].y < u.drawn[b->sid].y;
    });
    const float size = 64.0f * dp * std::clamp(std::sqrt(u.zoom), 0.7f, 1.6f);
    const float px = ImGui::GetFontSize() * 0.9f;
    /* NOBODY STANDS ON ANYONE: figures closer on screen than a figure's width
     * are pushed apart (me held still), a few rounds a frame. From the glided
     * places, so it is as steady as they are. Where the engine is sure two
     * people are a step apart, they are drawn shoulder to shoulder, not merged. */
    std::map<std::string, ImVec2> spot;
    for (const live::Person* p : order) spot[p->sid] = ImVec2(c.x + u.drawn[p->sid].x * ppm, c.y + u.drawn[p->sid].y * ppm);
    const float room = size * 0.95f;
    for (int round = 0; round < 8; ++round)
        for (std::size_t i = 0; i < order.size(); ++i)
            for (std::size_t j = i + 1; j < order.size(); ++j) {
                ImVec2& a = spot[order[i]->sid];
                ImVec2& b = spot[order[j]->sid];
                float dx = b.x - a.x, dy = b.y - a.y, d = std::sqrt(dx * dx + dy * dy);
                if (d >= room) continue;
                if (d < 0.01f) dx = 1.0f, dy = 0.3f, d = std::sqrt(1.09f); // the same spot: apart sideways
                const float push = (room - d) / d;
                const bool ma = order[i]->me, mb = order[j]->me;
                const float wa = ma ? 0.0f : mb ? 1.0f : 0.5f, wb = mb ? 0.0f : ma ? 1.0f : 0.5f;
                a.x -= dx * push * wa, a.y -= dy * push * wa;
                b.x += dx * push * wb, b.y += dy * push * wb;
            }
    for (const live::Person* p : order) {
        const ImVec2 sp = spot[p->sid];
        const ImVec2 at(sp.x - size * 0.5f, sp.y - size * 0.5f);
        const float alpha = p->me ? 1.0f : (float)std::clamp(1.0 - (p->seen_ago - 6.0) / 20.0, 0.35, 1.0);
        dl->AddEllipseFilled(ImVec2(at.x + size * 0.5f, at.y + size * 0.98f), ImVec2(size * 0.34f, size * 0.07f),
                             IM_COL32(0, 0, 0, 40)); // a shadow to stand on
        figure(dl, at.x, at.y, size, *p, alpha);
        if (p->me) dl->AddCircle(ImVec2(at.x + size * 0.5f, at.y + size * 0.5f), size * 0.62f,
                                 ImGui::GetColorU32(ImGuiCol_CheckMark), 48, 2.0f * dp);
        label(dl, ImVec2(at.x + size * 0.5f, at.y - 2 * dp), name_of(*p), px,
              light ? IM_COL32(30, 30, 30, (int)(255 * alpha)) : IM_COL32(240, 240, 240, (int)(255 * alpha)),
              light ? IM_COL32(255, 255, 255, 190) : IM_COL32(0, 0, 0, 120));
        if (p->me) continue;
        ImGui::SetCursorScreenPos(at);
        ImGui::PushID(p->sid.c_str());
        if (ImGui::InvisibleButton("##who", ImVec2(size, size + px))) f.stack->push("card:" + p->sid);
        ImGui::PopID();
    }
    dl->PopClipRect();

    // over the ground: how many, and the way back to me
    ImGui::SetCursorScreenPos(ImVec2(p0.x + 10 * dp, p0.y + 8 * dp));
    const int others = (int)s.people.size() - 1;
    char line[160];
    if (others <= 0) std::snprintf(line, sizeof line, "Nobody near yet. Anyone with Hormiga open nearby appears here.");
    else if (s.heard > s.people.size() - 1)
        std::snprintf(line, sizeof line, "%d near you (the nearest %d shown)", (int)s.heard, others);
    else std::snprintf(line, sizeof line, "%d near you", others);
    ImGui::TextUnformatted(line);
    const float bw = 44.0f * dp;
    ImGui::SetCursorScreenPos(ImVec2(p1.x - bw * 3 - 24 * dp, p1.y - bw - 10 * dp));
    if (ImGui::Button(ICON_FA_MINUS, ImVec2(bw, bw))) u.zoom = std::max(0.25f, u.zoom / 1.4f);
    ImGui::SameLine();
    if (ImGui::Button(ICON_FA_PLUS, ImVec2(bw, bw))) u.zoom = std::min(6.0f, u.zoom * 1.4f);
    ImGui::SameLine();
    if (ImGui::Button(ICON_FA_LOCATION_CROSSHAIRS, ImVec2(bw, bw))) {
        u.pan = ImVec2(0, 0);
        u.zoom = 1.0f;
    }
    ImGui::SetCursorScreenPos(ImVec2(p0.x, p1.y)); // the screen's content ends where the ground does
    ImGui::Dummy(ImVec2(0, 0));
}

/* ── A CARD: one of them ──────────────────────────────────────────────────── */
void HormigaApp::PhoneUi::plaza_card(HormigaApp& app, PhoneUi& ph, Frame& f, const std::string& sid) {
    SquareUi& u = ui();
    const float dp = ph.dp;
    const live::Square s = live::snapshot();
    const live::Person* here = nullptr;
    for (const auto& p : s.people)
        if (p.sid == sid) here = &p;
    auto was = u.seen.find(sid);
    if (!here && was == u.seen.end()) {
        maiz::dim_wrapped("They are not near any more.");
        if (ImGui::Button("Back to the plaza")) f.stack->pop();
        return;
    }
    const live::Person& p = here ? *here : was->second;
    ImDrawList* dl = ImGui::GetWindowDrawList();

    // who: the figure, large, the name over it
    {
        const float w = ImGui::GetContentRegionAvail().x, size = 140.0f * dp;
        const ImVec2 at = ImGui::GetCursorScreenPos();
        ImGui::PushFont(nullptr, ImGui::GetFontSize() * 1.35f);
        const std::string nm = name_of(p);
        const float tw = ImGui::CalcTextSize(nm.c_str()).x;
        ImGui::SetCursorScreenPos(ImVec2(at.x + (w - tw) * 0.5f, at.y));
        ImGui::TextUnformatted(nm.c_str());
        ImGui::PopFont();
        const ImVec2 fig(at.x + (w - size) * 0.5f, ImGui::GetCursorScreenPos().y);
        figure(dl, fig.x, fig.y, size, p, 1.0f);
        ImGui::Dummy(ImVec2(w, size + 6 * dp));
    }
    ImGui::TextUnformatted(kind_line(p.card.kind));
    if (p.card.kind == sq::Kind::station || p.card.serves) {
        if (p.card.kind != sq::Kind::station) ImGui::TextDisabled(ICON_FA_SERVER "  It also keeps databases for others");
        if (p.card.tier > 0) ImGui::TextDisabled("Says it is %s", tier_word(p.card.tier));
    }
    if (here) {
        char line[96];
        std::snprintf(line, sizeof line, "%s (roughly %.0f m)", how_far(p.meters), std::max(1.0, p.meters));
        ImGui::TextDisabled("%s", line);
    } else {
        ImGui::TextDisabled("Not heard for a while: they may have left");
    }

    // tags: given to a pin they read out
    ImGui::SeparatorText(ICON_FA_TAGS "  Tags");
    if (p.card.kind == sq::Kind::station) {
        maiz::dim_wrapped("A station is given databases to keep, not tags (Databases > Sharing).");
        return;
    }
    State& b = state();
    fresh(b);
    std::string& pin = u.pins[sid];
    if (pin.empty()) {
        maiz::dim_wrapped("To give them a tag, ask them for their pin: the twelve words on their Plaza page. Nothing "
                          "near you can read it from the air, so it is the only way to be sure it is them.");
        if (u.typed_for != sid) u.typed[0] = 0, u.typed_for = sid;
        ImGui::SetNextItemWidth(-FLT_MIN);
        ImGui::InputTextWithHint("##pin", "their twelve words", u.typed, sizeof u.typed);
        std::string why;
        const std::string got = typed_pin(u.typed, &why);
        if (!got.empty() && got == b.pin) maiz::dim_wrapped("That is your own pin.");
        else if (!got.empty()) pin = got, u.typed[0] = 0;
        else if (u.typed[0]) maiz::dim_wrapped(why.empty() ? "Twelve words, or the first four letters of each." : why.c_str());
        return;
    }
    pin_pattern(pin, ImGui::GetFontSize() * 1.6f);
    ImGui::SameLine();
    ImGui::BeginGroup();
    ImGui::TextWrapped("%s", pin_words(pin).c_str());
    if (ImGui::SmallButton("Not them? Type it again")) pin.clear();
    ImGui::EndGroup();
    if (pin.empty()) return;

    const std::vector<const pz::Tag*> theirs = pz::tags_of(b.book, pin);
    if (theirs.empty()) maiz::dim_wrapped("You have given them no tag yet.");
    for (const pz::Tag* t : theirs) {
        ImGui::PushID(t->rune.c_str());
        ImGui::BulletText("%s%s", t->label.c_str(), t->local ? "  (only you see it)" : "");
        ImGui::SameLine();
        if (ImGui::SmallButton("Take back")) {
            const std::string label = t->label, to = pin;
            change(ph, b, [&](const pz::Book& bk) { return pz::take_back(bk, label, to, pz::iso_today()); },
                   "Took \"" + label + "\" back");
            ImGui::PopID();
            return;  // the book changed under the loop
        }
        ImGui::PopID();
    }
    // the tags not given to them yet, one tap each
    std::vector<pz::Tag> rest;
    for (const auto& t : b.book.tags)
        if (std::none_of(theirs.begin(), theirs.end(), [&](const pz::Tag* x) { return x->id == t.id; })) rest.push_back(t);
    if (!rest.empty()) ImGui::TextDisabled("Give them");
    for (const auto& t : rest) {
        ImGui::PushID(t.rune.c_str());
        const std::string text = std::string(ICON_FA_TAG "  ") + t.label + (t.local ? "  (only you)" : "");
        if (ImGui::Button(text.c_str())) {
            const std::string label = t.label, to = pin, name = p.card.name;
            change(ph, b, [&](const pz::Book& bk) { return pz::give(bk, label, to, name, pz::iso_today()); },
                   "Gave \"" + label + "\" to " + (name.empty() ? short_pin(to) : name));
        }
        ImGui::PopID();
        ImGui::SameLine();
        if (ImGui::GetContentRegionAvail().x < 120 * dp) ImGui::NewLine();
    }
    if (!rest.empty()) ImGui::NewLine();
    // a new tag, made and given in one go
    ImGui::SetNextItemWidth(-FLT_MIN);
    ImGui::InputTextWithHint("##newtag", "A new tag for them, e.g. neighbour", u.tag, sizeof u.tag);
    ImGui::Checkbox("Only for me (they never see it)", &u.tag_local);
    ImGui::BeginDisabled(!u.tag[0]);
    if (ImGui::Button(ICON_FA_PLUS "  Make it and give it", ImVec2(-FLT_MIN, 0))) {
        const std::string label = u.tag, id = hormiga::sync::plaza::new_tag_id(), to = pin, name = p.card.name;
        const bool local = u.tag_local;
        const bool exists = std::any_of(b.book.tags.begin(), b.book.tags.end(), [&](const pz::Tag& t) { return t.label == label; });
        if (id.empty()) maiz::show_snackbar(ph.snack, "No randomness on this device");
        else if ((exists || change(ph, b, [&](const pz::Book& bk) { return pz::new_tag(bk, id, label, "", pz::iso_today(), local); },
                                   "Made \"" + label + "\"")) &&
                 change(ph, b, [&](const pz::Book& bk) { return pz::give(bk, label, to, name, pz::iso_today()); },
                        "Gave \"" + label + "\" to " + (name.empty() ? short_pin(to) : name)))
            u.tag[0] = 0;
    }
    ImGui::EndDisabled();
    maiz::dim_wrapped("What a public tag opens, they get when they next join a database you share. A tag only "
                      "for you is your own note: it travels nowhere.");
    if (ImGui::Button(ICON_FA_TAGS "  All your tags")) f.stack->push("tags");
    (void)app;
}
