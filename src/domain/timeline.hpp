/* domain/timeline.hpp — periods of time, laid out (2026-12-04).
 *
 * The author, on Hormiga Calendar: "we are essentially creating an app to label
 * periods of time in different ways." An event is a SCHEDULED PERIOD: most last
 * under an hour, some a few hours, a trip several days, a term months, a plan
 * years. So the calendar's one object is a span of days with, optionally, a
 * time of day at each end, and every view is that span drawn at a scale:
 *
 *   Day / 3 days / Week  hours down the screen, a timed span a block, spans of
 *                        whole days in a strip above the hours
 *   Month                a span is a bar across the days of each week it
 *                        touches, packed into lanes, "+N" past what fits
 *   Year                 a LINEAR year: one row per month, one column per day
 *                        of the month, a span a bar along the rows it crosses,
 *                        years following years down the screen
 *   Schedule             the spans in order, from a day onward
 *
 * Everything here is arithmetic on days and minutes: no app, no scene, no
 * ImGui, so the phone, the desktop and any later front-end lay a calendar out
 * the same way, and tests/timeline_smoke.cpp checks it without a window.
 *
 * Days are counted from 1970-01-01 (domain/date_query.hpp's days_from_civil);
 * a span's last day is INCLUSIVE (a one-day event has d1 == d0). Minutes are
 * from midnight; -1 means the span takes whole days. */
#pragma once

#include "domain/date_query.hpp" // days_from_civil

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <string>
#include <vector>

namespace hormiga::timeline {

/* ── CIVIL DAYS ───────────────────────────────────────────────────────────── */
struct Ymd {
    int y = 1970, m = 1, d = 1;
};

/* Hinnant's civil_from_days, the inverse of days_from_civil. */
inline Ymd ymd_of(long long z) {
    z += 719468;
    const long long era = (z >= 0 ? z : z - 146096) / 146097;
    const unsigned doe = (unsigned)(z - era * 146097);
    const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const unsigned mp = (5 * doy + 2) / 153;
    const int d = (int)(doy - (153 * mp + 2) / 5 + 1);
    const int m = (int)(mp < 10 ? mp + 3 : mp - 9);
    return {(int)(yoe + era * 400) + (m <= 2), m, d};
}
inline long long day_of(const Ymd& c) { return days_from_civil(c.y, c.m, c.d); }
/* 0 = Sunday ... 6 = Saturday (1970-01-01 was a Thursday). */
inline int weekday(long long day) { return (int)(((day + 4) % 7 + 7) % 7); }
inline int days_in_month(int y, int m) {
    static const int k[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    const bool leap = (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
    return m == 2 && leap ? 29 : k[(m - 1 + 12) % 12];
}
/* A month moved by `by` months (any sign). */
inline Ymd add_months(Ymd c, int by) {
    int idx = c.y * 12 + (c.m - 1) + by;
    c.y = idx >= 0 ? idx / 12 : (idx - 11) / 12;
    c.m = idx - c.y * 12 + 1;
    c.d = std::min(c.d, days_in_month(c.y, c.m));
    return c;
}
/* The first day of the week holding `day`; `week_start` 0 = Sunday, 1 = Monday. */
inline long long week_of(long long day, int week_start) {
    return day - ((weekday(day) - week_start + 7) % 7);
}

inline const char* month_name(int m) {
    static const char* const k[] = {"January", "February", "March",     "April",   "May",      "June",
                                    "July",    "August",   "September", "October", "November", "December"};
    return k[(m - 1 + 12) % 12];
}
inline const char* month_short(int m) {
    static const char* const k[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                    "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    return k[(m - 1 + 12) % 12];
}
inline const char* weekday_short(int wd) {
    static const char* const k[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    return k[(wd % 7 + 7) % 7];
}
inline const char* weekday_letter(int wd) {
    static const char* const k[] = {"S", "M", "T", "W", "T", "F", "S"};
    return k[(wd % 7 + 7) % 7];
}

/* "HH:MM", "H:MM", "3pm", "3:30 PM", "noon" → minutes from midnight; -1 when it
 * is not a time of day (blank included: an all-day span). */
inline int parse_minutes(const std::string& s) {
    std::string t;
    for (const char c : s)
        if (!std::isspace((unsigned char)c)) t += (char)std::tolower((unsigned char)c);
    if (t.empty()) return -1;
    if (t == "noon") return 12 * 60;
    if (t == "midnight") return 0;
    int h = -1, mi = 0;
    char rest[8] = {};
    if (std::sscanf(t.c_str(), "%d:%d%7s", &h, &mi, rest) < 2 && std::sscanf(t.c_str(), "%d%7s", &h, rest) < 1)
        return -1;
    const std::string r = rest;
    const bool meridiem = r == "pm" || r == "p" || r == "am" || r == "a";
    if (!r.empty() && !meridiem) return -1;
    if (meridiem && (h < 1 || h > 12)) return -1; // "13:00am" is not a time
    if (r == "pm" || r == "p") h = h % 12 + 12;
    else if (meridiem) h = h % 12;
    if (h < 0 || h > 24 || (h == 24 && mi > 0) || mi < 0 || mi > 59) return -1;
    return std::min(h * 60 + mi, 24 * 60);
}
inline std::string hhmm(int minutes) {
    char b[8];
    std::snprintf(b, sizeof b, "%02d:%02d", minutes / 60 % 24, minutes % 60);
    return b;
}
/* "3 PM", "3:30 PM", or "15:30" on a 24-hour clock. */
inline std::string clock_label(int minutes, bool h24) {
    const int h = minutes / 60 % 24, m = minutes % 60;
    char b[16];
    if (h24) std::snprintf(b, sizeof b, "%02d:%02d", h, m);
    else if (m) std::snprintf(b, sizeof b, "%d:%02d %s", h % 12 ? h % 12 : 12, m, h < 12 ? "AM" : "PM");
    else std::snprintf(b, sizeof b, "%d %s", h % 12 ? h % 12 : 12, h < 12 ? "AM" : "PM");
    return b;
}

/* ── A SPAN, AND ITS SCALE ────────────────────────────────────────────────── */
struct Span {
    long long d0 = 0, d1 = 0; // first and last day, inclusive
    int t0 = -1, t1 = -1;     // minutes on d0 and on d1; -1 = whole days
    int key = 0;              // the caller's: which entry this is
    bool timed() const { return t0 >= 0; }
    long long days() const { return d1 - d0 + 1; }
};

/* The author's ladder: what a period of time is, by how long it is. */
enum class Scale { Moment, Hours, Day, Days, Weeks, Months, Years };
inline Scale scale_of(const Span& s) {
    const long long n = s.days();
    if (n <= 1) {
        if (!s.timed()) return Scale::Day;
        const int len = (s.t1 >= 0 ? s.t1 : s.t0) - s.t0;
        return len <= 60 ? Scale::Moment : Scale::Hours;
    }
    if (n < 14) return Scale::Days;
    if (n < 62) return Scale::Weeks;
    if (n < 730) return Scale::Months;
    return Scale::Years;
}
inline const char* scale_label(Scale s) {
    switch (s) {
    case Scale::Moment: return "up to an hour";
    case Scale::Hours: return "hours";
    case Scale::Day: return "all day";
    case Scale::Days: return "days";
    case Scale::Weeks: return "weeks";
    case Scale::Months: return "months";
    default: return "years";
    }
}
/* How long a span of days is, said the way a person would: "3 days",
 * "17 days, about 2 weeks", "109 days, about 4 months", "about 4 years". */
inline std::string length_label(const Span& s) {
    const long long n = s.days();
    char out[64];
    if (n < 14)
        std::snprintf(out, sizeof out, "%lld day%s", n, n == 1 ? "" : "s");
    else if (n < 61)
        std::snprintf(out, sizeof out, "%lld days, about %lld weeks", n, (n + 3) / 7);
    else if (n < 548)
        std::snprintf(out, sizeof out, "%lld days, about %lld months", n, (n * 100 + 1522) / 3044);
    else
        std::snprintf(out, sizeof out, "about %lld years", (n * 100 + 18262) / 36525);
    return out;
}

/* Does it belong in the strip of whole-day spans above a day's hours? A span
 * over midnight is drawn there too: hours down a column cannot hold it. */
inline bool spans_days(const Span& s) { return !s.timed() || s.d1 > s.d0; }

/* "Mon 3 Dec", "3–5 Dec", "28 Nov – 2 Dec", "Sep 2026 – Jun 2027": a span in
 * the fewest words that still say it. */
inline std::string span_label(const Span& s) {
    const Ymd a = ymd_of(s.d0), b = ymd_of(s.d1);
    char out[64];
    if (s.d0 == s.d1)
        std::snprintf(out, sizeof out, "%s %d %s", weekday_short(weekday(s.d0)), a.d, month_short(a.m));
    else if (s.days() >= 62 && a.d == 1 && b.d == days_in_month(b.y, b.m))
        std::snprintf(out, sizeof out, "%s %d \xe2\x80\x93 %s %d", month_short(a.m), a.y, month_short(b.m), b.y);
    else if (a.y == b.y && a.m == b.m)
        std::snprintf(out, sizeof out, "%d\xe2\x80\x93%d %s", a.d, b.d, month_short(a.m));
    else if (a.y == b.y)
        std::snprintf(out, sizeof out, "%d %s \xe2\x80\x93 %d %s", a.d, month_short(a.m), b.d, month_short(b.m));
    else
        std::snprintf(out, sizeof out, "%d %s %d \xe2\x80\x93 %d %s %d", a.d, month_short(a.m), a.y, b.d,
                      month_short(b.m), b.y);
    return out;
}

/* ── LANES: spans across a run of days ────────────────────────────────────
 * A run of `n` days from `r0` (a week row of the month, a month row of the
 * year). Every span touching it becomes a SEGMENT clipped to it, and segments
 * are packed into lanes so none overlaps: the longest first, then the
 * earliest, each into the first lane free across all its days — the order every
 * month grid uses, because a long bar placed first keeps its lane and the short
 * ones fill around it. */
struct Segment {
    int span = 0;        // index into the spans given
    int c0 = 0, c1 = 0;  // first and last column, inclusive, 0..n-1
    int lane = 0;
    bool cut_before = false, cut_after = false; // it goes on past the run's edge
};
inline std::vector<Segment> run_segments(const std::vector<Span>& spans, long long r0, int n) {
    std::vector<Segment> segs;
    const long long r1 = r0 + n - 1;
    for (int i = 0; i < (int)spans.size(); ++i) {
        const Span& s = spans[i];
        if (s.d1 < r0 || s.d0 > r1) continue;
        Segment g;
        g.span = i;
        g.c0 = (int)(std::max(s.d0, r0) - r0);
        g.c1 = (int)(std::min(s.d1, r1) - r0);
        g.cut_before = s.d0 < r0;
        g.cut_after = s.d1 > r1;
        segs.push_back(g);
    }
    std::stable_sort(segs.begin(), segs.end(), [&](const Segment& a, const Segment& b) {
        const long long la = spans[a.span].days(), lb = spans[b.span].days();
        if (la != lb) return la > lb;
        if (a.c0 != b.c0) return a.c0 < b.c0;
        return spans[a.span].t0 < spans[b.span].t0; // timed ones by their hour
    });
    std::vector<std::vector<bool>> used; // used[lane][column]
    for (Segment& g : segs) {
        int lane = 0;
        for (;; ++lane) {
            if (lane == (int)used.size()) used.emplace_back(n, false);
            bool free = true;
            for (int c = g.c0; c <= g.c1 && free; ++c) free = !used[lane][c];
            if (free) break;
        }
        for (int c = g.c0; c <= g.c1; ++c) used[lane][c] = true;
        g.lane = lane;
    }
    return segs;
}

/* How many segments touch each column but sit at lane >= `shown`: what a
 * cell's "+N" counts. */
inline std::vector<int> hidden_per_column(const std::vector<Segment>& segs, int n, int shown) {
    std::vector<int> out(n, 0);
    for (const Segment& g : segs)
        if (g.lane >= shown)
            for (int c = g.c0; c <= g.c1; ++c) ++out[c];
    return out;
}

/* ── COLUMNS: timed spans down one day ────────────────────────────────────
 * Blocks that overlap in time share the day's width: each gets a column and the
 * number of columns of the cluster it belongs to (a cluster is a run of blocks
 * each overlapping the run so far). Given in any order; answered in that order. */
struct Column {
    int col = 0, cols = 1;
};
inline std::vector<Column> overlap_columns(const std::vector<std::pair<int, int>>& blocks) {
    const int n = (int)blocks.size();
    std::vector<int> order(n);
    for (int i = 0; i < n; ++i) order[i] = i;
    std::stable_sort(order.begin(), order.end(), [&](int a, int b) {
        if (blocks[a].first != blocks[b].first) return blocks[a].first < blocks[b].first;
        return blocks[a].second > blocks[b].second;
    });
    std::vector<Column> out(n);
    std::vector<int> cluster;  // the blocks of the open cluster
    std::vector<int> col_end;  // per column: when its last block ends
    int cluster_end = -1;
    auto close = [&]() {
        for (const int i : cluster) out[i].cols = (int)col_end.size();
        cluster.clear();
        col_end.clear();
    };
    for (const int i : order) {
        const int s = blocks[i].first, e = std::max(blocks[i].second, blocks[i].first + 1);
        if (!cluster.empty() && s >= cluster_end) close();
        cluster_end = cluster.empty() ? e : std::max(cluster_end, e);
        int c = 0;
        while (c < (int)col_end.size() && col_end[c] > s) ++c;
        if (c == (int)col_end.size()) col_end.push_back(e);
        else col_end[c] = e;
        out[i].col = c;
        cluster.push_back(i);
    }
    close();
    return out;
}

/* ── THE VIEWS ────────────────────────────────────────────────────────────── */
enum class View { Schedule, Day, ThreeDay, Week, Month, Year };
inline constexpr View kViews[] = {View::Schedule, View::Day, View::ThreeDay, View::Week, View::Month, View::Year};
inline const char* view_label(View v) {
    switch (v) {
    case View::Schedule: return "Schedule";
    case View::Day: return "Day";
    case View::ThreeDay: return "3 days";
    case View::Week: return "Week";
    case View::Month: return "Month";
    default: return "Year";
    }
}
inline const char* view_key(View v) {
    switch (v) {
    case View::Schedule: return "schedule";
    case View::Day: return "day";
    case View::ThreeDay: return "3day";
    case View::Week: return "week";
    case View::Month: return "month";
    default: return "year";
    }
}
inline View view_from_key(const std::string& k) {
    for (const View v : kViews)
        if (k == view_key(v)) return v;
    if (k == "agenda") return View::Schedule; // a calview's older word
    return View::Month;
}
/* How many day columns a timed view shows. */
inline int view_days(View v) { return v == View::Day ? 1 : v == View::ThreeDay ? 3 : v == View::Week ? 7 : 0; }

/* The first day a view shows when it is on `anchor`. Day and 3 days start ON
 * the anchor (3 days is "what is imminent"); a week starts on its week's first
 * day; a month and a year on their first. */
inline long long view_first(View v, long long anchor, int week_start) {
    const Ymd c = ymd_of(anchor);
    switch (v) {
    case View::Week: return week_of(anchor, week_start);
    case View::Month: return days_from_civil(c.y, c.m, 1);
    case View::Year: return days_from_civil(c.y, 1, 1);
    default: return anchor;
    }
}
/* The anchor one step on (`dir` +1) or back (-1): a day, three days, a week,
 * a month, a year. Schedule steps by a week. */
inline long long view_step(View v, long long anchor, int dir) {
    switch (v) {
    case View::Day: return anchor + dir;
    case View::ThreeDay: return anchor + 3 * dir;
    case View::Week:
    case View::Schedule: return anchor + 7 * dir;
    case View::Month: return day_of(add_months(ymd_of(anchor), dir));
    default: {
        Ymd c = ymd_of(anchor);
        c.y += dir;
        c.d = std::min(c.d, days_in_month(c.y, c.m));
        return day_of(c);
    }
    }
}

/* The month grid: its first cell, and how many week rows the month needs
 * (4 to 6 — only the rows it touches, so a short month is not padded). */
inline long long month_first_cell(int y, int m, int week_start) {
    return week_of(days_from_civil(y, m, 1), week_start);
}
inline int month_rows(int y, int m, int week_start) {
    const long long first = month_first_cell(y, m, week_start);
    const long long last = days_from_civil(y, m, days_in_month(y, m));
    return (int)((last - first) / 7 + 1);
}

/* ── THE MONTH LIST (2026-12-04, round two) ───────────────────────────────
 * The author: "i would like to be able to scroll in the month view." Months
 * stacked down the screen, each its name then its weeks. A month as one number
 * (y*12 + m-1) so a run of them is a range; each block's top from the ones
 * above it, so the month at a scroll offset, and the offset of a month, are a
 * lookup — which is how *today* and *Find a month* scroll to theirs. */
inline int month_index(int y, int m) { return y * 12 + (m - 1); }
inline Ymd month_of_index(int i) {
    const int y = i >= 0 ? i / 12 : -((-i + 11) / 12);
    return {y, i - y * 12 + 1, 1};
}
/* `count`+1 tops: block k spans [tops[k], tops[k+1]). */
inline std::vector<float> month_tops(int from, int count, int week_start, float head, float row) {
    std::vector<float> tops(1, 0.0f);
    for (int k = 0; k < count; ++k) {
        const Ymd m = month_of_index(from + k);
        tops.push_back(tops.back() + head + row * (float)month_rows(m.y, m.m, week_start));
    }
    return tops;
}
/* The block an offset falls in (clamped to the list). */
inline int month_at(const std::vector<float>& tops, float y) {
    if (tops.size() < 2) return 0;
    const auto it = std::upper_bound(tops.begin(), tops.end(), y);
    return std::clamp((int)(it - tops.begin()) - 1, 0, (int)tops.size() - 2);
}

/* ── DRAWING TIME ON THE HOURS (2026-12-04, round two) ────────────────────
 * The author: add an event "using gestures to create the event on the
 * timeline". A finger pressed on one slot and moved to another draws a block
 * in quarter hours: the slot pressed is always in it, it reaches the slot the
 * finger is in (up or down), and it is at least one step long. Minutes of the
 * day, [t0, t1). */
inline std::pair<int, int> drawn_block(int pressed, int now, int step = 15) {
    pressed = std::clamp(pressed, 0, 24 * 60 - 1);
    now = std::clamp(now, 0, 24 * 60);
    const int a = pressed / step * step;
    if (now >= a) return {a, std::min(24 * 60, std::max(a + step, (now + step - 1) / step * step))};
    return {now / step * step, a + step};
}

/* ── MOVING A BLOCK (round three, 2026-12-06) ─────────────────────────────
 * The author: "move around the events once made, maybe by a long hold press on
 * an event, and then it can be draggable". Held still, a block lifts; dragged,
 * it lands where the finger is, held at the point it was picked up by (`grab`
 * minutes below its start), in quarter hours, kept whole inside the day. */
inline int moved_start(int finger, int grab, int length, int step = 15) {
    length = std::clamp(length, 0, 24 * 60);
    const int raw = finger - grab;
    const int snapped = (raw >= 0 ? raw + step / 2 : raw - step / 2) / step * step;
    return std::clamp(snapped, 0, 24 * 60 - length);
}

/* What a move writes, as `set` commands, from the fields as they are: the day
 * shifted by the days it moved (a repeat's whole series moves with it, and a
 * span keeps its length), and the times moved to `to_start` with the same
 * length. An end time that was never set stays unset. Empty when nothing moves. */
struct MoveFields {
    std::string date, end_date, start_time, end_time;
};
inline std::vector<std::string> move_commands(const std::string& name, const MoveFields& was, long long day_delta,
                                              int to_start) {
    std::vector<std::string> out;
    auto set = [&](const char* k, const std::string& v) { out.push_back("set " + name + " " + k + " \"" + v + "\""); };
    auto shifted = [&](const std::string& iso) {
        int y = 0, m = 0, d = 0;
        if (!parse_iso_date(iso, y, m, d)) return iso;
        const Ymd s = ymd_of(days_from_civil(y, m, d) + day_delta);
        char b[16];
        std::snprintf(b, sizeof b, "%04d-%02d-%02d", s.y, s.m, s.d);
        return std::string(b);
    };
    if (day_delta && !was.date.empty()) {
        set("date", shifted(was.date));
        if (!was.end_date.empty()) set("end_date", shifted(was.end_date));
    }
    const int t0 = parse_minutes(was.start_time), t1 = parse_minutes(was.end_time);
    if (t0 >= 0 && to_start >= 0 && to_start != t0) {
        set("start_time", hhmm(to_start));
        if (t1 >= 0) set("end_time", hhmm(std::min(24 * 60 - 1, to_start + std::max(0, t1 - t0))));
    }
    return out;
}

/* ── FINDING A MONTH ──────────────────────────────────────────────────────
 * The search beside the month's name: "march", "mar 2027", "marzo 27",
 * "2027-03", "3/2027", "2027", "next month", "last year", "today". A month
 * named without a year is the NEXT one (this month counts): in December,
 * "march" is the March coming up, which is what a person planning means.
 * Spanish names too: the organizations Hormiga is for often plan in both. */
struct MonthHit {
    int y = 0, m = 0;
    bool year_only = false; // "2027": the year, not a month in it
};
inline std::string lowered(const std::string& s) {
    std::string out;
    for (const char c : s) out += (char)std::tolower((unsigned char)c);
    return out;
}
/* Every month whose English or Spanish name starts with `word` (3+ letters,
 * or a whole name), by number; Spanish accents may be typed or left out. */
inline std::vector<int> months_named(const std::string& word) {
    static const char* const es[] = {"enero", "febrero", "marzo", "abril", "mayo", "junio", "julio", "agosto",
                                     "septiembre", "octubre", "noviembre", "diciembre"};
    std::vector<int> out;
    if (word.size() < 3) {
        if (word == "my") out.push_back(5);
        return out;
    }
    for (int m = 1; m <= 12; ++m) {
        const std::string en = lowered(month_name(m)), sp = es[m - 1];
        if (en.rfind(word, 0) == 0 || sp.rfind(word, 0) == 0 || (m == 9 && word.rfind("setiembre", 0) == 0))
            out.push_back(m);
    }
    return out;
}
inline std::vector<std::string> words_of(const std::string& q) {
    std::vector<std::string> w;
    std::string cur;
    for (const char c : lowered(q)) {
        if (std::isalnum((unsigned char)c)) cur += c;
        else if (!cur.empty()) w.push_back(cur), cur.clear();
    }
    if (!cur.empty()) w.push_back(cur);
    return w;
}
inline bool all_digits(const std::string& s) {
    return !s.empty() && std::all_of(s.begin(), s.end(), [](char c) { return std::isdigit((unsigned char)c); });
}
/* A year as typed: "2027", or "27" meaning 2027. */
inline int year_of_word(const std::string& w) {
    if (!all_digits(w) || w.size() > 4) return 0;
    const int v = std::stoi(w);
    if (w.size() == 2) return 2000 + v;
    return w.size() == 4 && v >= 1000 ? v : 0;
}
/* Every reading of the query, best first (the search lists them; Enter takes
 * the first). Empty when it reads as no month at all. */
inline std::vector<MonthHit> find_months(const std::string& q, int ty, int tm) {
    std::vector<MonthHit> out;
    const std::vector<std::string> w = words_of(q);
    if (w.empty()) return out;
    auto push = [&](int y, int m, bool yo = false) {
        for (const MonthHit& h : out)
            if (h.y == y && h.m == m && h.year_only == yo) return;
        out.push_back({y, m, yo});
    };
    const std::string all = lowered(q);
    if (w[0] == "today" || w[0] == "now" || w[0] == "hoy" || all == "this month") push(ty, tm);
    if (w.size() >= 2 && (w[0] == "next" || w[0] == "last" || w[0] == "this")) {
        const int dir = w[0] == "next" ? 1 : w[0] == "last" ? -1 : 0;
        if (w[1].rfind("month", 0) == 0) {
            const Ymd c = add_months({ty, tm, 1}, dir);
            push(c.y, c.m);
        } else if (w[1].rfind("year", 0) == 0) {
            push(ty + dir, 1, true);
        }
    }
    // "2027-03", "3/2027", "03 2027", "2027 3"
    if (w.size() >= 2 && all_digits(w[0]) && all_digits(w[1]) && w[0].size() <= 4 && w[1].size() <= 4) {
        const int a = std::stoi(w[0]), b = std::stoi(w[1]);
        if (year_of_word(w[0]) && w[0].size() == 4 && b >= 1 && b <= 12) push(year_of_word(w[0]), b);
        else if (a >= 1 && a <= 12 && year_of_word(w[1])) push(year_of_word(w[1]), a);
    }
    // "march", "mar 2027", "2027 march", "marzo 27"
    int year = 0;
    std::vector<int> named;
    for (const std::string& word : w) {
        if (const int y = year_of_word(word)) year = y;
        else if (named.empty()) named = months_named(word);
    }
    for (const int m : named) {
        if (year) push(year, m);
        else push(m >= tm ? ty : ty + 1, m); // the next one, this month counting
    }
    if (named.empty() && w.size() == 1 && year_of_word(w[0]) && w[0].size() == 4) push(year, 1, true);
    return out;
}

} // namespace hormiga::timeline
