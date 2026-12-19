/* plaza_smoke.cpp — Hormiga Plaza's book (domain/plaza.hpp) and its tokens
 * (sync/plaza_token.hpp), checked with no window and no radio. 2026-12-09.
 *
 * The author's own example policy, with generic names: "family" opens every
 * database but personal.miga and love.miga; "partner" opens love.miga;
 * "friend" hangouts.miga; "coworker" work.miga; "club" CLUB.miga with the
 * right to share it; "club_volunteer" CLUB.miga to view only. The cases:
 *   - tags ADD: a person with family + partner has love.miga too;
 *   - `except` limits only its own grant; the strongest right wins, and says
 *     which tags gave it;
 *   - a grant naming a database that is not on the device opens nothing;
 *   - taking a tag back takes its access back; giving it again restores it;
 *   - a person with no tag has nothing; a tag with no grant opens nothing;
 *   - every change is a dispatcher command, and the book survives
 *     export/import (what replay and the file on disk are);
 *   - typed input that could break a command is refused before dispatch;
 *   - a token verifies only for its tag, its pin and its epoch. */
#include "domain/plaza.hpp"
#include "sync/plaza_token.hpp"

#include <iostream>
#include <string>

static int failures = 0;
#define CHECK(cond)                                                                \
    do {                                                                           \
        if (!(cond)) {                                                             \
            ++failures;                                                            \
            std::cerr << "FAIL " << __FILE__ << ":" << __LINE__ << "  " #cond "\n"; \
        }                                                                          \
    } while (0)

namespace pz = hormiga::plaza;
namespace tok = hormiga::sync::plaza;

static int seen = 0;
static void ok(const char* what) {
    std::cout << (failures == seen ? "  ok   " : "  FAILED ") << what << '\n';
    seen = failures;
}

static bool run(maiz::Core& c, const pz::Commands& cmds) {
    std::string err;
    const bool r = pz::apply(c, cmds, err);
    if (!r) std::cerr << "  (" << err << ")\n";
    return r;
}

static const std::string PIN_SPOUSE = "0123456789abcdef0123456789abcdef";
static const std::string PIN_COUSIN = "11111111111111111111111111111111";
static const std::string PIN_VOLUNTEER = "22222222222222222222222222222222";
static const std::string PIN_MEMBER = "33333333333333333333333333333333";
static const std::string PIN_STRANGER = "44444444444444444444444444444444";

static const std::vector<std::string> ON_DEVICE = {"personal.miga", "love.miga", "hangouts.miga",
                                                   "work.miga",     "CLUB.miga", "recipes.miga"};

static void test_policy() {
    maiz::Core c;
    pz::register_plaza_glyphs(c);
    const std::string today = "2026-12-09";
    int n = 0;
    auto id = [&] {
        const std::string h = "0123456789abcdef";
        std::string s(32, '0');
        s[31] = h[++n % 16];
        s[30] = 'a';
        return s;
    };
    for (const char* label : {"family", "partner", "friend", "coworker", "club", "club_volunteer"})
        CHECK(run(c, pz::new_tag(pz::book_of(c), id(), label, "", today)));
    CHECK(pz::book_of(c).tags.size() == 6);

    CHECK(run(c, pz::grant(pz::book_of(c), "family", {"*"}, {"personal.miga", "love.miga"}, pz::Right::edit)));
    CHECK(run(c, pz::grant(pz::book_of(c), "partner", {"love.miga"}, {}, pz::Right::edit)));
    CHECK(run(c, pz::grant(pz::book_of(c), "friend", {"hangouts.miga"}, {}, pz::Right::edit)));
    CHECK(run(c, pz::grant(pz::book_of(c), "coworker", {"work.miga"}, {}, pz::Right::edit)));
    CHECK(run(c, pz::grant(pz::book_of(c), "club", {"CLUB.miga"}, {}, pz::Right::share)));
    CHECK(run(c, pz::grant(pz::book_of(c), "club_volunteer", {"CLUB.miga"}, {}, pz::Right::view)));
    // a grant naming a database that is not here opens nothing
    CHECK(run(c, pz::grant(pz::book_of(c), "friend", {"gone.miga"}, {}, pz::Right::view)));

    CHECK(run(c, pz::give(pz::book_of(c), "family", PIN_SPOUSE, "spouse", today)));
    CHECK(run(c, pz::give(pz::book_of(c), "partner", PIN_SPOUSE, "spouse", today)));
    CHECK(run(c, pz::give(pz::book_of(c), "family", PIN_COUSIN, "cousin", today)));
    CHECK(run(c, pz::give(pz::book_of(c), "club_volunteer", PIN_VOLUNTEER, "", today)));
    CHECK(run(c, pz::give(pz::book_of(c), "club", PIN_MEMBER, "", today)));
    CHECK(run(c, pz::give(pz::book_of(c), "club_volunteer", PIN_MEMBER, "", today)));

    const pz::Book b = pz::book_of(c);
    CHECK(b.gifts.size() == 6 && b.grants.size() == 7);

    auto spouse = pz::resolve(b, PIN_SPOUSE, ON_DEVICE);
    CHECK(spouse.count("love.miga") && spouse["love.miga"].right == pz::Right::edit);
    CHECK(spouse["love.miga"].because == std::vector<std::string>{"partner"});
    CHECK(!spouse.count("personal.miga"));
    CHECK(spouse.count("recipes.miga") && spouse.count("work.miga") && spouse.count("CLUB.miga"));
    CHECK(spouse.size() == 5);
    ok("tags add: family + partner opens love.miga, and still not personal.miga");

    auto cousin = pz::resolve(b, PIN_COUSIN, ON_DEVICE);
    CHECK(!cousin.count("love.miga") && !cousin.count("personal.miga") && cousin.size() == 4);
    ok("`except` limits only its own grant");

    auto vol = pz::resolve(b, PIN_VOLUNTEER, ON_DEVICE);
    CHECK(vol.size() == 1 && vol["CLUB.miga"].right == pz::Right::view);
    auto member = pz::resolve(b, PIN_MEMBER, ON_DEVICE);
    CHECK(member.size() == 1 && member["CLUB.miga"].right == pz::Right::share);
    CHECK((member["CLUB.miga"].because == std::vector<std::string>{"club", "club_volunteer"}));
    ok("the strongest right wins, and the reasons list the tag that gave it first");

    CHECK(pz::resolve(b, PIN_STRANGER, ON_DEVICE).empty());
    CHECK(!pz::resolve(b, PIN_SPOUSE, ON_DEVICE).count("gone.miga"));
    ok("a stranger has nothing; a database that is not here is never opened");

    auto who = pz::who_may(b, "CLUB.miga");
    CHECK(who.size() == 4 && who[PIN_MEMBER] == pz::Right::share && who[PIN_VOLUNTEER] == pz::Right::view &&
          who[PIN_SPOUSE] == pz::Right::edit);
    CHECK(pz::who_may(b, "personal.miga").empty());
    ok("who_may lists everyone a database is open to, with their right");

    // taking back, and giving again
    CHECK(run(c, pz::take_back(pz::book_of(c), "partner", PIN_SPOUSE, today)));
    CHECK(!pz::resolve(pz::book_of(c), PIN_SPOUSE, ON_DEVICE).count("love.miga"));
    CHECK(!pz::take_back(pz::book_of(c), "partner", PIN_SPOUSE, today).ok());
    CHECK(run(c, pz::give(pz::book_of(c), "partner", PIN_SPOUSE, "spouse", today)));
    CHECK(pz::resolve(pz::book_of(c), PIN_SPOUSE, ON_DEVICE).count("love.miga"));
    CHECK(!pz::give(pz::book_of(c), "partner", PIN_SPOUSE, "", today).ok());
    ok("a tag taken back takes its access with it; given again, it comes back once");

    // a grant replaced, then removed
    CHECK(run(c, pz::grant(pz::book_of(c), "club_volunteer", {"CLUB.miga", "recipes.miga"}, {}, pz::Right::view)));
    CHECK(pz::resolve(pz::book_of(c), PIN_VOLUNTEER, ON_DEVICE).size() == 2);
    CHECK(pz::book_of(c).grants.size() == 7);
    CHECK(run(c, pz::ungrant(pz::book_of(c), "club_volunteer", pz::Right::view)));
    CHECK(pz::resolve(pz::book_of(c), PIN_VOLUNTEER, ON_DEVICE).empty());
    ok("granting a tag again replaces its lists; ungranting closes them");

    // the book survives its own file
    maiz::Core again(c.export_state());
    pz::register_plaza_glyphs(again);
    const pz::Book b2 = pz::book_of(again);
    CHECK(b2.tags.size() == 6 && b2.gifts.size() == 6 && b2.grants.size() == 6);
    CHECK(pz::resolve(b2, PIN_SPOUSE, ON_DEVICE).size() == 5);
    ok("the book survives export and import");

    /* WHAT A JOINER IS GIVEN (2026-12-09): the sharer's book decides, by the
     * joiner's proven pin; nothing said means share (a join approved by its
     * code); never more than the sharer holds. */
    CHECK(pz::join_right(b, PIN_VOLUNTEER, "CLUB.miga", pz::Right::share) == pz::Right::view);
    CHECK(pz::join_right(b, PIN_MEMBER, "CLUB.miga", pz::Right::share) == pz::Right::share);
    CHECK(pz::join_right(b, PIN_SPOUSE, "love.miga", pz::Right::share) == pz::Right::edit);
    CHECK(pz::join_right(b, PIN_STRANGER, "CLUB.miga", pz::Right::share) == pz::Right::share);
    CHECK(pz::join_right(b, PIN_MEMBER, "CLUB.miga", pz::Right::edit) == pz::Right::edit);
    CHECK(pz::join_right(b, "not a pin", "CLUB.miga", pz::Right::share) == pz::Right::share);
    ok("a joiner's right comes from the sharer's book, capped by what the sharer holds");
}

static void test_refusals() {
    maiz::Core c;
    pz::register_plaza_glyphs(c);
    const std::string id = "abcdefabcdefabcdefabcdefabcdef01";
    CHECK(!pz::new_tag(pz::book_of(c), id, "it's", "", "d").ok());
    CHECK(!pz::new_tag(pz::book_of(c), id, "a\\", "", "d").ok());
    CHECK(!pz::new_tag(pz::book_of(c), id, "", "", "d").ok());
    CHECK(!pz::new_tag(pz::book_of(c), id, "   ", "", "d").ok());
    CHECK(!pz::new_tag(pz::book_of(c), id, std::string(33, 'a'), "", "d").ok());
    CHECK(!pz::new_tag(pz::book_of(c), "XYZ", "ok", "", "d").ok());
    CHECK(!pz::new_tag(pz::book_of(c), id, "ok", "red", "d").ok());
    CHECK(pz::new_tag(pz::book_of(c), id, "confianza plena", "#aa00ff", "d").ok());
    CHECK(pz::new_tag(pz::book_of(c), id, "\xc3\xb1" "and\xc3\xba", "", "d").ok());  // another script's letters
    CHECK(run(c, pz::new_tag(pz::book_of(c), id, "trusted", "", "d")));
    CHECK(!pz::new_tag(pz::book_of(c), "abcdefabcdefabcdefabcdefabcdef02", "trusted", "", "d").ok());
    CHECK(!pz::give(pz::book_of(c), "trusted", "not-a-pin", "", "d").ok());
    CHECK(!pz::give(pz::book_of(c), "nobody", PIN_STRANGER, "", "d").ok());
    CHECK(!pz::grant(pz::book_of(c), "trusted", {"work.miga"}, {"love.miga"}, pz::Right::view).ok());
    CHECK(!pz::grant(pz::book_of(c), "trusted", {"../etc/passwd"}, {}, pz::Right::view).ok());
    CHECK(!pz::grant(pz::book_of(c), "trusted", {"a b.miga"}, {}, pz::Right::view).ok());
    CHECK(!pz::grant(pz::book_of(c), "trusted", {}, {}, pz::Right::view).ok());
    CHECK(!pz::grant(pz::book_of(c), "trusted", {"*"}, {"*"}, pz::Right::view).ok());
    CHECK(!pz::grant(pz::book_of(c), "trusted", {"*"}, {}, pz::Right::none).ok());
    { // Q190: "every database" is the ones here now; a later one is nobody's until chosen
        const std::vector<std::string> here = {"a.miga", "b.miga", "c.miga"};
        CHECK((pz::freeze({"*"}, {"b.miga"}, here) == std::vector<std::string>{"a.miga", "c.miga"}));
        CHECK((pz::freeze({"c.miga", "*"}, {}, here) == std::vector<std::string>{"c.miga", "a.miga", "b.miga"}));
        CHECK((pz::freeze({"x.miga"}, {}, here) == std::vector<std::string>{"x.miga"}));
        CHECK(pz::freeze({"*"}, {}, {}).empty());
        const std::vector<std::string> frozen = pz::freeze({"*"}, {}, here);
        pz::Book f;
        f.tags.push_back({});
        f.tags[0].id = "t", f.tags[0].label = "kin";
        f.gifts.push_back({"", "t", PIN_COUSIN, "", "2026-12-09", false});
        f.grants.push_back({});
        f.grants[0].tag_id = "t", f.grants[0].databases = frozen, f.grants[0].right = pz::Right::view;
        const std::vector<std::string> later = {"a.miga", "b.miga", "c.miga", "new.miga"};
        CHECK(pz::resolve(f, PIN_COUSIN, later).size() == 3 && !pz::resolve(f, PIN_COUSIN, later).count("new.miga"));
        f.grants[0].databases = {"*"}; // the option kept: "and new ones"
        CHECK(pz::resolve(f, PIN_COUSIN, later).count("new.miga"));
    }
    CHECK(!pz::keep_given(pz::book_of(c), PIN_STRANGER, "", "x", "short", "d").ok());
    std::string err;
    CHECK(!pz::apply(c, pz::give(pz::book_of(c), "nobody", PIN_STRANGER, "", "d"), err) && !err.empty());
    ok("what could break a command, or name a path, is refused before dispatch");

    // retiring tokens moves the epoch; keeping a given tag is idempotent
    CHECK(run(c, pz::retire_tokens(pz::book_of(c), "trusted")));
    CHECK(pz::book_of(c).tag_by_label("trusted")->epoch == 2);
    const std::string t64(64, 'b');
    CHECK(run(c, pz::keep_given(pz::book_of(c), PIN_SPOUSE, "spouse", "familia", t64, "d")));
    const auto keep2 = pz::keep_given(pz::book_of(c), PIN_SPOUSE, "spouse", "familia", t64, "d");
    CHECK(keep2.ok() && keep2.cmds.empty());
    CHECK(pz::book_of(c).given.size() == 1 && pz::book_of(c).given[0].label == "familia");
    ok("retiring moves the epoch on; a tag given to me is kept once");
}

/* ONLINE VIEW (Q192, 2026-12-09): the weakest right that opens anything. A
 * stronger tag wins over it, it round-trips by name, and a joiner whose only
 * right is online view is told so by join_right, which is what makes the host
 * turn them away (lan_threads.cpp) rather than hand over the room key. */
static void test_online_view() {
    maiz::Core c;
    pz::register_plaza_glyphs(c);
    const std::string today = "2026-12-09";
    CHECK(run(c, pz::new_tag(pz::book_of(c), std::string(30, '0') + "b1", "guest", "", today)));
    CHECK(run(c, pz::new_tag(pz::book_of(c), std::string(30, '0') + "b2", "club", "", today)));
    CHECK(run(c, pz::grant(pz::book_of(c), "guest", {"CLUB.miga"}, {}, pz::Right::online_view)));
    CHECK(run(c, pz::grant(pz::book_of(c), "club", {"CLUB.miga"}, {}, pz::Right::view)));
    CHECK(run(c, pz::give(pz::book_of(c), "guest", PIN_COUSIN, "", today)));
    CHECK(run(c, pz::give(pz::book_of(c), "guest", PIN_MEMBER, "", today)));
    CHECK(run(c, pz::give(pz::book_of(c), "club", PIN_MEMBER, "", today)));
    const pz::Book b = pz::book_of(c);
    CHECK(pz::resolve(b, PIN_COUSIN, ON_DEVICE)["CLUB.miga"].right == pz::Right::online_view);
    CHECK(pz::resolve(b, PIN_MEMBER, ON_DEVICE)["CLUB.miga"].right == pz::Right::view);  // the stronger tag
    CHECK(pz::join_right(b, PIN_COUSIN, "CLUB.miga", pz::Right::share) == pz::Right::online_view);
    CHECK(pz::join_right(b, PIN_MEMBER, "CLUB.miga", pz::Right::share) == pz::Right::view);
    CHECK(pz::parse_right("online-view") == pz::Right::online_view);
    CHECK(std::string(pz::right_name(pz::Right::online_view)) == "online-view");
    CHECK(pz::Right::none < pz::Right::online_view && pz::Right::online_view < pz::Right::view);
    CHECK(pz::parse_held("online-view", true) == pz::Right::online_view);
    CHECK(!pz::send_refusal(pz::Right::online_view, "CLUB.miga").empty());
    ok("online view: below view, beaten by a stronger tag, and never a join");

    // a pin read aloud, and typed back (the Plaza screen)
    const std::string pin = "75a04e3267e0df8c167f68290ea20da0";
    CHECK(pz::pin_for_reading(pin) == "75a0 4e32 67e0 df8c 167f 6829 0ea2 0da0");
    CHECK(pz::pin_from_typed(pz::pin_for_reading(pin)) == pin);
    CHECK(pz::pin_from_typed("75A0-4E32-67E0-DF8C-167F-6829-0EA2-0DA0") == pin);
    CHECK(pz::pin_from_typed(" 75a0\t4e32 67e0 df8c 167f 6829 0ea2 0da0 ") == pin);
    CHECK(pz::pin_from_typed("75a0 4e32").empty());
    CHECK(pz::pin_from_typed(pin + "0").empty());
    CHECK(pz::pin_from_typed("zz" + pin.substr(2)).empty());
    ok("a pin read aloud in groups, and typed back with spaces, dashes or capitals");
}

static void test_held() {
    CHECK(pz::parse_held("", false) == pz::Right::share);        // no file: this device's own
    CHECK(pz::parse_held("view\n", true) == pz::Right::view);
    CHECK(pz::parse_held(" edit \r\n", true) == pz::Right::edit);
    CHECK(pz::parse_held("share", true) == pz::Right::share);
    CHECK(pz::parse_held("", true) == pz::Right::view);           // a file that says nothing fails closed
    CHECK(pz::parse_held("admin", true) == pz::Right::view);
    CHECK(pz::send_refusal(pz::Right::share, "CLUB.miga").empty());
    const std::string why = pz::send_refusal(pz::Right::view, "CLUB.miga");
    CHECK(why.find("CLUB.miga") != std::string::npos && why.find("view") != std::string::npos);
    CHECK(!pz::send_refusal(pz::Right::edit, "x.miga").empty());
    ok("what this device holds: no file is share, a garbled one is view, and below share is refused");
}

static void test_tokens() {
    const std::string seed(32, '\x07'), other_seed(32, '\x08');
    const std::string m = tok::master_key(seed);
    CHECK(m.size() == 32 && m == tok::master_key(seed) && m != tok::master_key(other_seed));
    CHECK(tok::master_key("short").empty());
    const std::string id = tok::new_tag_id(), id2 = tok::new_tag_id();
    CHECK(pz::is_hex(id, 32) && id != id2);
    const std::string k = tok::tag_key(m, id), k2 = tok::tag_key(m, id2);
    CHECK(k.size() == 32 && k != k2 && k != m);
    CHECK(tok::tag_key(m, "ABC").empty());
    const std::string t = tok::token(k, id, PIN_SPOUSE, 1);
    CHECK(pz::is_hex(t, 64));
    CHECK(tok::verify(k, id, PIN_SPOUSE, 1, t));
    CHECK(!tok::verify(k, id, PIN_COUSIN, 1, t));   // another person
    CHECK(!tok::verify(k, id, PIN_SPOUSE, 2, t));   // the epoch moved on
    CHECK(!tok::verify(k2, id2, PIN_SPOUSE, 1, t)); // another tag
    CHECK(!tok::verify(tok::tag_key(tok::master_key(other_seed), id), id, PIN_SPOUSE, 1, t));  // another giver
    std::string flipped = t;
    flipped[10] = flipped[10] == 'a' ? 'b' : 'a';
    CHECK(!tok::verify(k, id, PIN_SPOUSE, 1, flipped));
    CHECK(!tok::verify(k, id, PIN_SPOUSE, 1, t.substr(0, 63)));
    CHECK(tok::token(k, id, PIN_SPOUSE, 0).empty());
    ok("a token verifies only for its tag, its person, its epoch and its giver");
}

int main() {
    std::cout << "plaza smoke\n";
    test_policy();
    test_refusals();
    test_online_view();
    test_held();
    test_tokens();
    if (failures) {
        std::cerr << failures << " failure(s)\n";
        return 1;
    }
    std::cout << "\nall passed\n";
    return 0;
}
