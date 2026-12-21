/* domain/plaza.hpp — Hormiga Plaza's book: the tags a person gives, to whom,
 * and which databases each tag opens. Pure: a scene in, answers out; changes
 * go out as dispatcher commands. (okf/concepts/sections/plaza.md)
 *
 * The author (2026-12-09): instead of "friending", a person BESTOWS TAGS on
 * another, a label only the giver chooses ("trusted"), several per person;
 * and *"tags do not immediately grant access"*: a separate screen maps
 * DATABASES to tags, with how much access, whole databases only for now. Once
 * configured, sharing happens by itself.
 *
 * WHERE THIS LIVES. Not in any database: who I trust is a fact about me, not
 * about one organization's data, the way the profile is (lan-sharing.md §1).
 * The book is a small Void Core document of its own beside the profile, so
 * every change to it is a logged, replayable command like any other (the
 * members registry is built the same way, lan_internal.hpp).
 *
 * FOUR KINDS, all in the `plaza` mantle:
 *   plaza_tag     a tag I can give: a random id (what the crypto binds; the
 *                 label can be renamed without re-giving), the label, a colour,
 *                 and an epoch that moves on to revoke every token at once
 *   plaza_gift    I gave tag T to the person whose X-Wing key pin is P
 *   plaza_grant   tag T opens these databases ("*" = all, minus `except`)
 *                 with this right
 *   plaza_given   a tag someone gave ME (their label, their pin, the token)
 *
 * PEOPLE ARE NAMED BY THEIR POST-QUANTUM PIN (kem_fingerprint_of, 32 hex), the
 * same pin the members registry and station lines hold. A name and an avatar
 * are what a person CALLS themselves and anyone can copy them; the pin is
 * what a protocol-3 handshake proves. So a gift is to a pin, and the name
 * beside it is only a note of what they were called when it was given.
 *
 * RIGHTS ARE ORDERED: view < edit < share. A person holding several tags gets,
 * per database, the strongest right any of their tags grants: tags add, they
 * never subtract (the author's example: "family" opens everything except
 * love.miga, and "partner" opens love.miga; a person with both has both). An
 * `except` limits only its own grant. What a right MEANS on the wire (who can
 * write, who can admit) is the enforcement question in plaza.md §5, not this
 * header's.
 */
#pragma once

#include "domain/scene_value.hpp"  // field_value
#include "voidmaiz/embed.hpp"     // maiz::Core: register_glyph, dispatch
#include "voidmaiz/project.hpp"   // project_scene
#include "voidmaiz/scene.hpp"

#include <algorithm>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace hormiga::plaza {

inline constexpr const char* kMantle = "plaza";

/* online_view (Q192, 2026-12-09) sits below view: read live from a serving
 * peer, never a copy, never the room key (plaza.md 5c). The order matters:
 * resolution takes the strongest. Stored by name, never by number. */
enum class Right { none = 0, online_view = 1, view = 2, edit = 3, share = 4 };

inline const char* right_name(Right r) {
    switch (r) {
        case Right::online_view: return "online-view";
        case Right::view: return "view";
        case Right::edit: return "edit";
        case Right::share: return "share";
        default: return "none";
    }
}

inline Right parse_right(const std::string& s) {
    if (s == "online-view") return Right::online_view;
    if (s == "view") return Right::view;
    if (s == "edit") return Right::edit;
    if (s == "share") return Right::share;
    return Right::none;
}

/* ── what a book holds ─────────────────────────────────────────────────── */

struct Tag {
    std::string rune;   // the rune's name in the book
    std::string id;     // 32 hex: what tokens bind; never shown
    std::string label;  // what the giver calls it
    std::string color;  // "#rrggbb" or ""
    int epoch = 1;      // moves on to revoke every token of this tag
    /* 2026-12-20 (the author: "Some tags can be just for you, local and not
     * public"): a local tag is my own note on a person. It is never sent, so
     * they never see it, and it carries no token. It may still open databases
     * here: the book decides, and the book is mine. */
    bool local = false;
};

struct Gift {
    std::string rune;
    std::string tag_id;
    std::string to;       // the receiver's X-Wing pin (32 hex)
    std::string to_name;  // what they called themselves then (a note, not an identity)
    std::string given;    // ISO date
    bool revoked = false;
};

struct Grant {
    std::string rune;
    std::string tag_id;
    std::vector<std::string> databases;  // {"*"} = every database on this device, later ones too (Q190: the option)
    std::vector<std::string> except;     // only meaningful with "*"
    Right right = Right::view;
};

struct Given {  // a tag someone gave me
    std::string rune;
    std::string from;       // their pin
    std::string from_name;
    std::string label;      // THEIR label for it: what they chose to call me
    std::string token;      // hex; proves the gift to them or a station acting for them
    std::string received;
};

struct Book {
    std::vector<Tag> tags;
    std::vector<Gift> gifts;
    std::vector<Grant> grants;
    std::vector<Given> given;

    const Tag* tag_by_id(const std::string& id) const {
        for (const auto& t : tags)
            if (t.id == id) return &t;
        return nullptr;
    }
    const Tag* tag_by_label(const std::string& label) const {
        for (const auto& t : tags)
            if (t.label == label) return &t;
        return nullptr;
    }
};

/* ── checks on what a person types ─────────────────────────────────────── */

inline bool is_hex(const std::string& s, std::size_t n) {
    if (s.size() != n) return false;
    for (char c : s)
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    return true;
}

inline bool valid_pin(const std::string& s) { return is_hex(s, 32); }

/* A pin as someone reads it aloud: eight groups of four (the Plaza screen,
 * 2026-12-10). And back from what someone typed: spaces, tabs and dashes
 * dropped, upper case lowered; "" when what is left is not a pin. */
inline std::string pin_for_reading(const std::string& pin) {
    std::string out;
    for (std::size_t i = 0; i < pin.size(); ++i) {
        if (i && i % 4 == 0) out += ' ';
        out += pin[i];
    }
    return out;
}
inline std::string pin_from_typed(const std::string& typed) {
    std::string s;
    for (char ch : typed) {
        if (ch == ' ' || ch == '-' || ch == '\t') continue;
        s += (ch >= 'A' && ch <= 'Z') ? (char)(ch - 'A' + 'a') : ch;
    }
    return valid_pin(s) ? s : std::string();
}

/* A label is what a person types and remembers: letters (any script), digits,
 * spaces, '-' and '_', 1 to 32 bytes, not only spaces. No quotes and no
 * backslash, so a command argument can never be broken by one. */
inline bool valid_label(const std::string& s) {
    if (s.empty() || s.size() > 32 || s.find_first_not_of(' ') == std::string::npos) return false;
    for (unsigned char c : s) {
        if (c >= 0x80) continue;  // UTF-8: another script's letters
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == ' ' || c == '-' ||
            c == '_')
            continue;
        return false;
    }
    return true;
}

/* A database as the book names it: its file name on this device (work.miga),
 * or "*". Whole databases only, by the author's ruling; no folders, no parts. */
inline bool valid_database(const std::string& s) {
    if (s == "*") return true;
    if (s.empty() || s.size() > 128 || s.front() == '.' || s.find("..") != std::string::npos) return false;
    for (unsigned char c : s)
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' || c == '-' ||
              c == '_'))
            return false;
    return true;
}

inline bool valid_color(const std::string& s) {
    if (s.empty()) return true;
    if (s.size() != 7 || s[0] != '#') return false;
    for (std::size_t i = 1; i < 7; ++i) {
        const char c = s[i];
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'))) return false;
    }
    return true;
}

/* ── the kinds ─────────────────────────────────────────────────────────── */

inline void register_plaza_glyphs(maiz::Core& core) {
    core.register_glyph(
        R"({"glyph":"plaza_tag","label":"A tag I give","fields":["tag_id","label","color","epoch","created","scope"],)"
        R"("hints":{"color":"#c2185b","face":{"w":220,"h":90},"category":"Plaza",)"
        R"("editors":{"created":"date","scope":"combo:public,local"},)"
        R"__("labels":{"tag_id":"Id (what the crypto binds; never shown)","label":"Label (only I see it as mine)",)__"
        R"__("color":"Colour","epoch":"Epoch (moves on to revoke every token)","created":"Made",)__"
        R"__("scope":"Public (they see it) or local (only me)"}}})__");
    core.register_glyph(
        R"({"glyph":"plaza_gift","label":"A tag I gave","fields":["tag_id","to","to_name","given","revoked"],)"
        R"("hints":{"color":"#ad1457","face":{"w":220,"h":100},"category":"Plaza",)"
        R"("editors":{"given":"date","revoked":"date"},)"
        R"__("labels":{"tag_id":"Tag","to":"To (their post-quantum key pin)","to_name":"They called themselves",)__"
        R"__("given":"Given","revoked":"Taken back"}}})__");
    core.register_glyph(
        R"({"glyph":"plaza_grant","label":"What a tag opens","fields":["tag_id","databases","except","right"],)"
        R"("hints":{"color":"#6a1b9a","face":{"w":240,"h":100},"category":"Plaza",)"
        R"("editors":{"right":"combo:view,edit,share"},)"
        R"__("labels":{"tag_id":"Tag","databases":"Databases (* = all, comma-separated)",)__"
        R"__("except":"Except (with *)","right":"Right"}}})__");
    core.register_glyph(
        R"({"glyph":"plaza_given","label":"A tag given to me","fields":["from","from_name","label","token","received"],)"
        R"("hints":{"color":"#00838f","face":{"w":220,"h":100},"category":"Plaza",)"
        R"("editors":{"received":"date"},)"
        R"__("labels":{"from":"From (their post-quantum key pin)","from_name":"They called themselves",)__"
        R"__("label":"Their label for me","token":"Token (proves it to them)","received":"Received"}}})__");
}

/* ── reading ───────────────────────────────────────────────────────────── */

inline std::vector<std::string> split_list(const std::string& s) {
    std::vector<std::string> out;
    std::string cur;
    std::istringstream in(s);
    while (std::getline(in, cur, ',')) {
        while (!cur.empty() && cur.front() == ' ') cur.erase(cur.begin());
        while (!cur.empty() && cur.back() == ' ') cur.pop_back();
        if (!cur.empty()) out.push_back(cur);
    }
    return out;
}

inline std::string join_list(const std::vector<std::string>& v) {
    std::string out;
    for (const auto& s : v) out += (out.empty() ? "" : ",") + s;
    return out;
}

inline Book read_book(const maiz::Scene& sc) {
    Book b;
    for (const auto& n : sc.nodes) {
        auto f = [&](const char* k) { return field_value(n, k); };
        if (n.glyph == "plaza_tag") {
            Tag t{n.name, f("tag_id"), f("label"), f("color"), 1, f("scope") == "local"};
            const std::string e = f("epoch");
            if (!e.empty() && e.find_first_not_of("0123456789") == std::string::npos && e.size() < 9)
                t.epoch = std::max(1, std::stoi(e));
            if (is_hex(t.id, 32)) b.tags.push_back(std::move(t));
        } else if (n.glyph == "plaza_gift") {
            Gift g{n.name, f("tag_id"), f("to"), f("to_name"), f("given"), !f("revoked").empty()};
            if (is_hex(g.tag_id, 32) && valid_pin(g.to)) b.gifts.push_back(std::move(g));
        } else if (n.glyph == "plaza_grant") {
            Grant g{n.name, f("tag_id"), split_list(f("databases")), split_list(f("except")),
                    parse_right(f("right"))};
            if (is_hex(g.tag_id, 32) && g.right != Right::none) b.grants.push_back(std::move(g));
        } else if (n.glyph == "plaza_given") {
            Given g{n.name, f("from"), f("from_name"), f("label"), f("token"), f("received")};
            if (valid_pin(g.from)) b.given.push_back(std::move(g));
        }
    }
    return b;
}

/* ── resolving: what may this person have? ─────────────────────────────── */

/* The tags I have given this pin and not taken back. */
inline std::vector<const Tag*> tags_of(const Book& b, const std::string& pin) {
    std::vector<const Tag*> out;
    for (const auto& g : b.gifts)
        if (g.to == pin && !g.revoked)
            if (const Tag* t = b.tag_by_id(g.tag_id); t && std::find(out.begin(), out.end(), t) == out.end())
                out.push_back(t);
    return out;
}

struct Access {
    Right right = Right::none;
    std::vector<std::string> because;  // the labels whose grants gave it (strongest first)
};

/* Per database on this device, the strongest right any of the person's tags
 * grants, and which tags gave it. Databases not in `on_device` are ignored: a
 * grant naming one that is gone opens nothing. O(gifts + grants x databases):
 * a book is one person's, tens of rows, never a database's size. */
inline std::map<std::string, Access> resolve(const Book& b, const std::string& pin,
                                             const std::vector<std::string>& on_device) {
    std::map<std::string, Access> out;
    for (const Tag* t : tags_of(b, pin)) {
        for (const auto& g : b.grants) {
            if (g.tag_id != t->id) continue;
            const bool all = std::find(g.databases.begin(), g.databases.end(), "*") != g.databases.end();
            for (const auto& db : on_device) {
                const bool named = std::find(g.databases.begin(), g.databases.end(), db) != g.databases.end();
                const bool excepted = std::find(g.except.begin(), g.except.end(), db) != g.except.end();
                if (!(named || (all && !excepted))) continue;
                Access& a = out[db];
                if (g.right > a.right) {
                    a.right = g.right;
                    a.because.insert(a.because.begin(), t->label);
                } else if (std::find(a.because.begin(), a.because.end(), t->label) == a.because.end()) {
                    a.because.push_back(t->label);
                }
            }
        }
    }
    return out;
}

/* Everyone the book opens `db` to, with their right: what the transfer screen
 * and a station acting for me read. */
inline std::map<std::string, Right> who_may(const Book& b, const std::string& db) {
    std::set<std::string> pins;
    for (const auto& g : b.gifts)
        if (!g.revoked) pins.insert(g.to);
    std::map<std::string, Right> out;
    for (const auto& p : pins) {
        auto r = resolve(b, p, {db});
        if (auto it = r.find(db); it != r.end() && it->second.right != Right::none) out[p] = it->second.right;
    }
    return out;
}

/* ── WHAT THIS DEVICE HOLDS, AND PASSING IT ON (2026-12-09) ──────────────────
 * The author: a viewer "still gets the whole database and the keys", and
 * "hormiga will just not permit the user to SEND the database to anyone
 * easily". So a device records, per database, the right it was given (a
 * `right` file in that database's keyring), and every path that passes a
 * database on (hosting a share, granting it in the book, sending a copy)
 * asks `send_refusal` first. An honest client refuses; a modified one need
 * not, and the file can be copied outside Hormiga: that is why the online-only
 * view and leak tracing are research (plaza.md §5), not this.
 *
 * NO FILE MEANS SHARE: the device's own databases, and every database joined
 * before this existed, where every member was trusted alike. A file that says
 * something unknown means view: a garbled record fails closed. */
inline Right parse_held(const std::string& text, bool exists) {
    if (!exists) return Right::share;
    std::string s;
    for (char ch : text)
        if (ch != ' ' && ch != '\n' && ch != '\r' && ch != '\t') s += ch;
    const Right r = parse_right(s);
    return r == Right::none ? Right::view : r;
}

/* Empty when `held` may pass `what` on; otherwise the sentence a person sees. */
inline std::string send_refusal(Right held, const std::string& what) {
    if (held == Right::share) return {};
    return "this device holds " + what + " with " + right_name(held) +
           ", which does not include passing it on: the person who shared it with you can give you share";
}

/* The right a joiner is given, decided on the SHARER's device: what the book
 * opens to their proven post-quantum pin for this database (by file name),
 * or, when the book says nothing, share: a join approved by comparing the
 * code is today's full membership. Never more than the sharer holds. A right
 * below share also keeps the database's vault (its API keys) on the sharer's
 * side: "no api keys or anything". */
inline Right join_right(const Book& b, const std::string& pin, const std::string& db, Right held) {
    Right r = Right::share;
    if (valid_pin(pin)) {
        auto a = resolve(b, pin, {db});
        if (auto it = a.find(db); it != a.end() && it->second.right != Right::none) r = it->second.right;
    }
    return r < held ? r : held;
}

/* ── changing: dispatcher commands, never edits ────────────────────────── */

/* Every value below is checked first, so single quotes are enough: a label,
 * a pin, a database name and a colour hold no quote and no backslash. */
inline std::string q(const std::string& s) { return "'" + s + "'"; }

struct Commands {
    std::vector<std::string> cmds;
    std::string error;  // non-empty: nothing should be dispatched
    bool ok() const { return error.empty(); }
};

inline Commands new_tag(const Book& b, const std::string& id, const std::string& label, const std::string& color,
                        const std::string& today, bool local = false) {
    Commands c;
    if (!is_hex(id, 32)) c.error = "a tag id is 32 hex characters (made by the caller from randombytes)";
    else if (!valid_label(label)) c.error = "a tag's label is 1 to 32 letters, digits, spaces, '-' or '_'";
    else if (!valid_color(color)) c.error = "a colour is #rrggbb";
    else if (b.tag_by_label(label)) c.error = "you already have a tag called \"" + label + "\"";
    if (!c.ok()) return c;
    const std::string r = "t-" + id;
    c.cmds = {"rune new plaza_tag " + r, "set " + r + " tag_id " + q(id), "set " + r + " label " + q(label),
              "set " + r + " epoch '1'", "set " + r + " created " + q(today), "tag " + r + " +type:plaza_tag"};
    if (!color.empty()) c.cmds.push_back("set " + r + " color " + q(color));
    if (local) c.cmds.push_back("set " + r + " scope 'local'");
    return c;
}

inline Commands give(const Book& b, const std::string& label, const std::string& to, const std::string& to_name,
                     const std::string& today) {
    Commands c;
    const Tag* t = b.tag_by_label(label);
    if (!t) c.error = "you have no tag called \"" + label + "\" (make it first)";
    else if (!valid_pin(to)) c.error = "a person is named by their post-quantum key pin: 32 hex characters";
    else if (!to_name.empty() && !valid_label(to_name)) c.error = "a name note is 1 to 32 plain characters";
    if (!c.ok()) return c;
    const std::string r = "g-" + t->id + "-" + to;
    bool exists = false;
    for (const auto& g : b.gifts) {
        if (g.rune != r) continue;
        exists = true;
        if (!g.revoked) {
            c.error = "they already have \"" + label + "\" from you";
            return c;
        }
    }
    if (!exists) c.cmds.push_back("rune new plaza_gift " + r);
    c.cmds.push_back("set " + r + " tag_id " + q(t->id));
    c.cmds.push_back("set " + r + " to " + q(to));
    if (!to_name.empty()) c.cmds.push_back("set " + r + " to_name " + q(to_name));
    c.cmds.push_back("set " + r + " given " + q(today));
    if (exists) c.cmds.push_back("setjson " + r + " revoked null");
    if (!exists) c.cmds.push_back("tag " + r + " +type:plaza_gift");
    return c;
}

/* Taking one tag back from one person. Their token still verifies until the
 * tag's epoch moves on (`retire`), which also re-issues everyone else's. */
inline Commands take_back(const Book& b, const std::string& label, const std::string& from, const std::string& today) {
    Commands c;
    const Tag* t = b.tag_by_label(label);
    if (!t) {
        c.error = "you have no tag called \"" + label + "\"";
        return c;
    }
    for (const auto& g : b.gifts)
        if (g.tag_id == t->id && g.to == from && !g.revoked) {
            c.cmds = {"set " + g.rune + " revoked " + q(today)};
            return c;
        }
    c.error = "they do not have \"" + label + "\" from you";
    return c;
}

/* Move a tag's epoch on: every token of it stops verifying, and the people
 * who still have it are re-issued one at their next contact. */
inline Commands retire_tokens(const Book& b, const std::string& label) {
    Commands c;
    const Tag* t = b.tag_by_label(label);
    if (!t) c.error = "you have no tag called \"" + label + "\"";
    else c.cmds = {"set " + t->rune + " epoch " + q(std::to_string(t->epoch + 1))};
    return c;
}

/* Q190 (answered: "It shouldn't. however, i guess there could be an option"):
 * "every database" means the ones here now. Granting `*` without the option
 * writes the names on the device at that moment, minus `except`, so a database
 * made next month opens to nobody until someone chooses. A `*` kept in the book
 * is the option itself: "and new ones". Pure: the caller passes what is here. */
inline std::vector<std::string> freeze(const std::vector<std::string>& databases, const std::vector<std::string>& except,
                                       const std::vector<std::string>& on_device) {
    std::vector<std::string> out;
    auto add = [&](const std::string& d) {
        if (std::find(out.begin(), out.end(), d) == out.end()) out.push_back(d);
    };
    for (const auto& d : databases) {
        if (d != "*") add(d);
        else
            for (const auto& h : on_device)
                if (std::find(except.begin(), except.end(), h) == except.end()) add(h);
    }
    return out;
}

/* One grant per (tag, right): granting the same tag again with the same right
 * replaces its lists. */
inline Commands grant(const Book& b, const std::string& label, const std::vector<std::string>& databases,
                      const std::vector<std::string>& except, Right right) {
    Commands c;
    const Tag* t = b.tag_by_label(label);
    if (!t) c.error = "you have no tag called \"" + label + "\"";
    else if (right == Right::none) c.error = "a right is online-view, view, edit or share";
    else if (databases.empty()) c.error = "name at least one database, or * for all";
    else if (!except.empty() && std::find(databases.begin(), databases.end(), "*") == databases.end())
        c.error = "--except only means something with * (all databases)";
    for (const auto& d : databases)
        if (c.ok() && !valid_database(d)) c.error = "not a database name: " + d;
    for (const auto& d : except)
        if (c.ok() && (d == "*" || !valid_database(d))) c.error = "not a database name: " + d;
    if (!c.ok()) return c;
    const std::string r = "a-" + t->id + "-" + right_name(right);
    bool exists = false;
    for (const auto& g : b.grants) exists = exists || g.rune == r;
    if (!exists) c.cmds.push_back("rune new plaza_grant " + r);
    c.cmds.push_back("set " + r + " tag_id " + q(t->id));
    c.cmds.push_back("set " + r + " databases " + q(join_list(databases)));
    c.cmds.push_back("set " + r + " except " + q(join_list(except)));
    c.cmds.push_back("set " + r + " right " + q(right_name(right)));
    if (!exists) c.cmds.push_back("tag " + r + " +type:plaza_grant");
    return c;
}

inline Commands ungrant(const Book& b, const std::string& label, Right right) {
    Commands c;
    const Tag* t = b.tag_by_label(label);
    if (!t) {
        c.error = "you have no tag called \"" + label + "\"";
        return c;
    }
    const std::string r = "a-" + t->id + "-" + right_name(right);
    for (const auto& g : b.grants)
        if (g.rune == r) {
            c.cmds = {"rm " + r};
            return c;
        }
    c.error = "\"" + label + "\" grants nothing at " + right_name(right);
    return c;
}

/* Keep a tag someone gave me (arrived over a protocol-3 channel, so `from`
 * is the pin that handshake proved, never a claim). */
inline Commands keep_given(const Book& b, const std::string& from, const std::string& from_name,
                           const std::string& label, const std::string& token_hex, const std::string& today) {
    Commands c;
    if (!valid_pin(from)) c.error = "the giver's pin is 32 hex characters";
    else if (!valid_label(label)) c.error = "the label is 1 to 32 plain characters";
    else if (!from_name.empty() && !valid_label(from_name)) c.error = "the giver's name is 1 to 32 plain characters";
    else if (!is_hex(token_hex, 64)) c.error = "a token is 64 hex characters";
    if (!c.ok()) return c;
    const std::string r = "r-" + token_hex.substr(0, 32);
    for (const auto& g : b.given)
        if (g.rune == r) return c;  // already kept: nothing to do
    c.cmds = {"rune new plaza_given " + r,          "set " + r + " from " + q(from),
              "set " + r + " label " + q(label),    "set " + r + " token " + q(token_hex),
              "set " + r + " received " + q(today), "tag " + r + " +type:plaza_given"};
    if (!from_name.empty()) c.cmds.insert(c.cmds.begin() + 2, "set " + r + " from_name " + q(from_name));
    return c;
}

/* ── a live book ───────────────────────────────────────────────────────── */

/* Select the `plaza` mantle, making it on a new book. */
inline bool open_mantle(maiz::Core& core) {
    if (core.dispatch(std::string("use ") + kMantle).ok) return true;
    return core.dispatch(std::string("mantle new ") + kMantle).ok;
}

inline Book book_of(maiz::Core& core) {
    maiz::ProjectOptions po;
    po.mantle = kMantle;
    return read_book(maiz::project_scene(core, po));
}

/* Dispatch every command, stopping at the first refusal (whose text is the
 * error). The commands were built from the book as it is, so a refusal is a
 * bug or a race, and the caller does not save. */
inline bool apply(maiz::Core& core, const Commands& c, std::string& error) {
    if (!c.ok()) {
        error = c.error;
        return false;
    }
    if (!open_mantle(core)) {
        error = "cannot open the plaza mantle";
        return false;
    }
    for (const auto& cmd : c.cmds) {
        const maiz::Result r = core.dispatch(cmd);
        if (!r.ok) {
            error = "the plaza book refused `" + cmd.substr(0, 60) + "`: " + r.text();
            return false;
        }
    }
    return true;
}

}  // namespace hormiga::plaza
