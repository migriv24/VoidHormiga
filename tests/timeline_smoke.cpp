/* timeline_smoke.cpp — periods of time laid out (domain/timeline.hpp), and a
 * task's phases (domain/tasks.hpp), checked with no window. Hormiga Calendar,
 * 2026-12-04.
 *
 * What matters: a span keeps one lane across the days it covers; overlapping
 * hours share a day's width; the month grid has the rows the month touches; the
 * search finds the month a person means; a task's completion is the phase that
 * writes a time, and splitting links its parts to it. */
#include "../src/domain/tasks.hpp"
#include "../src/domain/timeline.hpp"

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

namespace tl = hormiga::timeline;
namespace tk = hormiga::tasks;

static long long D(int y, int m, int d) { return hormiga::days_from_civil(y, m, d); }

int main() {
    // ── civil days ──────────────────────────────────────────────────────────
    {
        const tl::Ymd c = tl::ymd_of(D(2026, 12, 4));
        CHECK(c.y == 2026 && c.m == 12 && c.d == 4);
        CHECK(tl::weekday(D(2026, 12, 4)) == 5);  // a Friday
        CHECK(tl::weekday(D(1970, 1, 1)) == 4);   // a Thursday
        CHECK(tl::days_in_month(2028, 2) == 29 && tl::days_in_month(2100, 2) == 28);
        const tl::Ymd j = tl::add_months({2026, 12, 31}, 2);
        CHECK(j.y == 2027 && j.m == 2 && j.d == 28);
        const tl::Ymd b = tl::add_months({2026, 1, 15}, -1);
        CHECK(b.y == 2025 && b.m == 12 && b.d == 15);
        CHECK(tl::week_of(D(2026, 12, 4), 0) == D(2026, 11, 29)); // Sunday first
        CHECK(tl::week_of(D(2026, 12, 4), 1) == D(2026, 11, 30)); // Monday first
    }
    // ── times of day ────────────────────────────────────────────────────────
    {
        CHECK(tl::parse_minutes("15:30") == 15 * 60 + 30);
        CHECK(tl::parse_minutes("3pm") == 15 * 60);
        CHECK(tl::parse_minutes("3:30 PM") == 15 * 60 + 30);
        CHECK(tl::parse_minutes("12am") == 0);
        CHECK(tl::parse_minutes("noon") == 720);
        CHECK(tl::parse_minutes("") == -1);
        CHECK(tl::parse_minutes("pm") == -1);
        CHECK(tl::parse_minutes("13:00am") == -1);
        CHECK(tl::parse_minutes("0pm") == -1);
        CHECK(tl::parse_minutes("24:30") == -1);
        CHECK(tl::parse_minutes("24:00") == 1440);
        // a number too long for an int is no month, not a crash
        CHECK(tl::find_months("999999999999 1", 2026, 12).empty());
        CHECK(tl::find_months("2027-999999999999", 2026, 12).empty());
        CHECK(tl::parse_minutes("soon") == -1);
        CHECK(tl::clock_label(15 * 60, false) == "3 PM");
        CHECK(tl::clock_label(9 * 60 + 5, false) == "9:05 AM");
        CHECK(tl::clock_label(0, false) == "12 AM");
        CHECK(tl::clock_label(15 * 60 + 30, true) == "15:30");
    }
    // ── the scale of a span (the author's ladder) ───────────────────────────
    {
        CHECK(tl::scale_of({D(2026, 1, 1), D(2026, 1, 1), 600, 630}) == tl::Scale::Moment);
        CHECK(tl::scale_of({D(2026, 1, 1), D(2026, 1, 1), 600, 900}) == tl::Scale::Hours);
        CHECK(tl::scale_of({D(2026, 1, 1), D(2026, 1, 1)}) == tl::Scale::Day);
        CHECK(tl::scale_of({D(2026, 1, 1), D(2026, 1, 4)}) == tl::Scale::Days);
        CHECK(tl::scale_of({D(2026, 9, 1), D(2026, 12, 18)}) == tl::Scale::Months); // a term
        CHECK(tl::scale_of({D(2026, 9, 1), D(2030, 6, 1)}) == tl::Scale::Years);   // a degree
        CHECK(tl::spans_days({D(2026, 1, 1), D(2026, 1, 2), 1320, 120})); // over midnight
        CHECK(!tl::spans_days({D(2026, 1, 1), D(2026, 1, 1), 600, 660}));
        CHECK(tl::span_label({D(2026, 12, 3), D(2026, 12, 5)}) == "3\xe2\x80\x93" "5 Dec");
        CHECK(tl::span_label({D(2026, 9, 1), D(2027, 6, 30)}) == "Sep 2026 \xe2\x80\x93 Jun 2027");
        CHECK(tl::length_label({D(2026, 12, 11), D(2026, 12, 13)}) == "3 days");
        CHECK(tl::length_label({D(2026, 12, 1), D(2026, 12, 17)}) == "17 days, about 2 weeks");
        CHECK(tl::length_label({D(2026, 9, 1), D(2026, 12, 18)}) == "109 days, about 4 months");
        CHECK(tl::length_label({D(2025, 9, 1), D(2029, 5, 31)}) == "about 4 years");
    }
    // ── lanes: a long span keeps its lane; short ones fill around it ─────────
    {
        const long long w0 = D(2026, 11, 29); // a Sunday-first week
        std::vector<tl::Span> s = {
            {D(2026, 11, 30), D(2026, 11, 30), 600, 660}, // Mon 10-11
            {D(2026, 11, 25), D(2026, 12, 2)},            // a trip, from last week to Wednesday
            {D(2026, 12, 2), D(2026, 12, 9)},             // a span into next week
            {D(2026, 12, 4), D(2026, 12, 4)},             // Friday, all day
        };
        const auto segs = tl::run_segments(s, w0, 7);
        CHECK(segs.size() == 4);
        auto find = [&](int span) {
            for (const auto& g : segs)
                if (g.span == span) return g;
            return tl::Segment{};
        };
        CHECK(find(1).lane == 0 && find(1).c0 == 0 && find(1).c1 == 3 && find(1).cut_before && !find(1).cut_after);
        CHECK(find(2).c0 == 3 && find(2).c1 == 6 && find(2).cut_after);
        CHECK(find(2).lane == 1); // it shares Wednesday with the trip
        CHECK(find(0).lane != find(1).lane);
        CHECK(find(3).lane == 0); // Friday is free in the first lane
        const auto more = tl::hidden_per_column(segs, 7, 1);
        CHECK(more[3] == 1 && more[1] == 1 && more[0] == 0);
    }
    // ── columns: overlapping hours share the day ─────────────────────────────
    {
        const auto cols = tl::overlap_columns({{600, 660}, {630, 720}, {700, 760}, {900, 960}});
        CHECK(cols[0].col == 0 && cols[1].col == 1 && cols[2].col == 0); // 11:40 fits under the first
        CHECK(cols[0].cols == 2 && cols[1].cols == 2 && cols[2].cols == 2);
        CHECK(cols[3].col == 0 && cols[3].cols == 1); // the afternoon is alone
    }
    // ── the views ───────────────────────────────────────────────────────────
    {
        CHECK(tl::month_rows(2026, 2, 0) == 4); // Feb 2026 starts on a Sunday: four whole weeks
        CHECK(tl::month_rows(2026, 8, 0) == 6); // Aug 2026 starts on a Saturday
        CHECK(tl::month_first_cell(2026, 12, 0) == D(2026, 11, 29));
        CHECK(tl::view_first(tl::View::Month, D(2026, 12, 4), 0) == D(2026, 12, 1));
        CHECK(tl::view_first(tl::View::ThreeDay, D(2026, 12, 4), 0) == D(2026, 12, 4));
        CHECK(tl::view_step(tl::View::Month, D(2026, 1, 31), 1) == D(2026, 2, 28));
        CHECK(tl::view_step(tl::View::Week, D(2026, 12, 4), -1) == D(2026, 11, 27));
        CHECK(tl::view_from_key("agenda") == tl::View::Schedule);
        CHECK(tl::view_days(tl::View::Week) == 7 && tl::view_days(tl::View::Year) == 0);
    }
    // ── finding a month ─────────────────────────────────────────────────────
    {
        auto first = [](const std::string& q) {
            const auto h = tl::find_months(q, 2026, 12);
            return h.empty() ? tl::MonthHit{} : h.front();
        };
        CHECK(first("march").y == 2027 && first("march").m == 3); // the March coming up
        CHECK(first("december").y == 2026 && first("december").m == 12); // this month counts
        CHECK(first("mar 2025").y == 2025 && first("mar 2025").m == 3);
        CHECK(first("marzo 27").y == 2027 && first("marzo 27").m == 3);
        CHECK(first("2027-03").y == 2027 && first("2027-03").m == 3);
        CHECK(first("3/2028").y == 2028 && first("3/2028").m == 3);
        CHECK(first("2029").year_only && first("2029").y == 2029);
        CHECK(first("next month").y == 2027 && first("next month").m == 1);
        CHECK(first("last month").m == 11);
        CHECK(tl::find_months("ma", 2026, 12).empty()); // too short to mean one
        CHECK(tl::find_months("ju", 2026, 12).empty());
        CHECK(tl::find_months("jun", 2026, 12).size() == 1); // jun: June (junio)
        CHECK(tl::find_months("septiembre", 2026, 12).front().m == 9);
        CHECK(tl::find_months("pizza", 2026, 12).empty());
    }
    // ── a task's phases ─────────────────────────────────────────────────────
    {
        maiz::SceneNode t;
        t.name = "paint-the-hall";
        t.glyph = "task";
        t.tags = {"type:task", "task"};
        CHECK(tk::phase_of(t) == tk::Phase::New);
        CHECK(tk::phase_commands(t, tk::Phase::Started) == std::vector<std::string>{"tag paint-the-hall +status:started"});
        t.tags.push_back("status:started");
        CHECK(tk::phase_of(t) == tk::Phase::Started);
        CHECK(tk::phase_commands(t, tk::Phase::Rethinking) ==
              std::vector<std::string>{"tag paint-the-hall -status:started +status:rethinking"});
        // completion writes the moment
        const auto done = tk::phase_commands(t, tk::Phase::Done, "2026-12-04 15:20");
        CHECK(done.size() == 2);
        CHECK(done[0] == "tag paint-the-hall -status:started +status:done");
        CHECK(done[1] == "set paint-the-hall done_at \"2026-12-04 15:20\"");
        // done, it has a day and a minute
        t.tags = {"type:task", "task", "status:done"};
        maiz::SceneField f;
        f.key = "done_at";
        f.value_json = "\"2026-12-04 15:20\"";
        t.fields.push_back(f);
        long long day = 0;
        CHECK(tk::done_day(t, day) && day == D(2026, 12, 4));
        CHECK(tk::done_minute(t) == 15 * 60 + 20);
        // and back: the moment is cleared
        const auto back = tk::phase_commands(t, tk::Phase::Started);
        CHECK(back.size() == 2 && back[0] == "tag paint-the-hall -status:done +status:started" &&
              back[1] == "set paint-the-hall done_at \"\"");
        // an event becomes a task by being given a phase
        maiz::SceneNode e;
        e.name = "fair";
        e.glyph = "event";
        CHECK(tk::phase_commands(e, tk::Phase::Started) == std::vector<std::string>{"tag fair +status:started +task"});
    }
    // ── splitting ───────────────────────────────────────────────────────────
    {
        maiz::SceneNode t;
        t.name = "fair";
        t.glyph = "task";
        const auto c = tk::split_commands(t, {{"book-hall", "Book the \"hall\""}, {"posters", "Posters"}});
        CHECK(c.size() == 8);
        CHECK(c[0] == "rune new task book-hall");
        CHECK(c[1] == "tag book-hall +type:task +task");
        CHECK(c[2] == "set book-hall title \"Book the \\\"hall\\\"\"");
        CHECK(c[3] == "link book-hall fair --relation part_of");
    }

    // ── the month list (round two): a run of months, their tops, a lookup ────
    {
        CHECK(tl::month_index(2026, 12) + 1 == tl::month_index(2027, 1));
        const tl::Ymd a = tl::month_of_index(tl::month_index(2027, 1));
        CHECK(a.y == 2027 && a.m == 1);
        const tl::Ymd b = tl::month_of_index(tl::month_index(-1, 12));
        CHECK(b.y == -1 && b.m == 12);
        // Dec 2026 (Monday weeks) has 5 rows, Feb 2027 has 4 (it starts on a Monday)
        const int from = tl::month_index(2026, 12);
        const auto tops = tl::month_tops(from, 3, 1, 40.0f, 100.0f);
        CHECK(tops.size() == 4);
        CHECK(tops[1] == 40.0f + 100.0f * (float)tl::month_rows(2026, 12, 1));
        CHECK(tl::month_rows(2027, 2, 1) == 4 && tops[3] - tops[2] == 440.0f);
        CHECK(tl::month_at(tops, 0.0f) == 0 && tl::month_at(tops, tops[1] - 1) == 0);
        CHECK(tl::month_at(tops, tops[1]) == 1 && tl::month_at(tops, tops[3] + 999) == 2);
        CHECK(tl::month_at(tops, -50.0f) == 0);
    }
    // ── drawing time on the hours (round two) ───────────────────────────────
    {
        CHECK((tl::drawn_block(600, 600) == std::pair<int, int>{600, 615}));  // a press: one step
        CHECK((tl::drawn_block(607, 700) == std::pair<int, int>{600, 705}));  // down: to the step the finger is in
        CHECK((tl::drawn_block(607, 530) == std::pair<int, int>{525, 615}));  // up: the slot pressed stays in it
        CHECK((tl::drawn_block(1430, 2000) == std::pair<int, int>{1425, 1440})); // never past midnight
        CHECK((tl::drawn_block(600, 690, 60) == std::pair<int, int>{600, 720}));
    }
    // ── moving a block by a long press (round three) ─────────────────────────
    {
        CHECK(tl::moved_start(640, 10, 60) == 630);    // held 10 min into it: the start follows by that
        CHECK(tl::moved_start(646, 0, 60) == 645);     // to the nearest quarter hour
        CHECK(tl::moved_start(653, 0, 60) == 660);
        CHECK(tl::moved_start(5, 30, 60) == 0);        // never before midnight
        CHECK(tl::moved_start(1430, 0, 90) == 1350);   // nor its end past the next one

        const tl::MoveFields ev{"2026-12-06", "", "13:30", "14:30"};
        auto same_day = tl::move_commands("ev", ev, 0, 16 * 60 + 30);
        CHECK(same_day.size() == 2);
        CHECK(same_day.size() == 2 && same_day[0] == "set ev start_time \"16:30\"" &&
              same_day[1] == "set ev end_time \"17:30\""); // keeps its length
        auto two_on = tl::move_commands("ev", ev, 2, 13 * 60 + 30);
        CHECK(two_on.size() == 1 && two_on[0] == "set ev date \"2026-12-08\""); // the day alone
        auto across = tl::move_commands("ev", tl::MoveFields{"2026-12-31", "2027-01-01", "23:00", ""}, 1, 9 * 60);
        CHECK(across.size() == 3 && across[0] == "set ev date \"2027-01-01\"" &&
              across[1] == "set ev end_date \"2027-01-02\"" && across[2] == "set ev start_time \"09:00\"");
        CHECK(tl::move_commands("ev", ev, 0, 13 * 60 + 30).empty()); // put back where it was: nothing
    }

    // ── a task's moments, and the time between them ──────────────────────────
    {
        const long long a = tk::moment_minutes("2026-12-04 10:00"), b = tk::moment_minutes("2026-12-04 14:20");
        CHECK(a > 0 && b - a == 260);
        CHECK(tk::moment_minutes("someday") == -1 && tk::moment_minutes("2026-13-01 10:00") == -1);
        CHECK(tk::gap_label(b - a) == "4 h 20 min");
        CHECK(tk::gap_label(40) == "40 min" && tk::gap_label(0) == "at once" && tk::gap_label(120) == "2 h");
        CHECK(tk::gap_label(3 * 1440) == "3 days" && tk::gap_label(1440) == "1 day");
        CHECK(tk::gap_label(35 * 1440) == "5 weeks");
    }

    if (failures) {
        std::cerr << failures << " check(s) failed\n";
        return 1;
    }
    std::cout << "timeline_smoke: ok\n";
    return 0;
}
