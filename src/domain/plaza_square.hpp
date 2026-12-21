/* domain/plaza_square.hpp — the open plaza on the air: what a device's beacon
 * says, page by page, and how the pages heard are put back together
 * (2026-12-20; okf/concepts/sections/plaza.md §3).
 *
 * The author: "the middle button is the plaza, where it shows people, not on
 * the same network, but within bluetooth distance ... the distance of the
 * bluetooth signal can more or less be reflected on the plaza itself ... We
 * also need to consider the signals these devices share with each other, to
 * establish relative positionings from each other."
 *
 * A BEACON is 13 bytes (Void Hammer's kBeaconBytes), connectionless, read by
 * anyone nearby: no connection is ever opened to be seen, so a crowd costs
 * nothing but airtime. A card does not fit in 13 bytes, so a device turns
 * through PAGES, one every half second:
 *
 *   byte 0      version (high nibble, 1) and page type (low nibble)
 *   bytes 1-4   this session's id: random each time the app opens
 *   bytes 5-12  the page:
 *     type 0    who: device kind, the look's four bytes, flags (serves,
 *               reliability tier, how many pages of what I hear follow),
 *               the name's length in bytes, transmit
 *               power at one metre (signed, 0 = not said)
 *     type 1-3  the name, eight bytes a page (24 at most, cut on a UTF-8
 *               boundary)
 *     type 8-11 what I hear: two entries a page, each the first three bytes
 *               of a session id and its smoothed strength (signed dBm); my
 *               eight nearest at most
 *
 * WHAT IT NEVER CARRIES (plaza §3, Q199; the author 2026-12-20: "we should not
 * be sharing confidential information such as what databases a user is
 * actually a part of"): a key, a pin, an address, a database, a room. The
 * session id is new each time the app opens, so the beacon itself does not
 * follow a person from one day to the next; what they chose to show (a name, a
 * look) is theirs to change. There is no hiding while the app is open (the
 * author: no ghost mode).
 *
 * Pure: no radio, no clock (callers pass `now`), no I/O. */
#pragma once

#include "domain/look.hpp"

#include <algorithm>
#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace hormiga::plaza::square {

inline constexpr std::size_t kPageBytes = 13;
inline constexpr int kVersion = 1;
inline constexpr std::size_t kNameMax = 24;    // bytes
inline constexpr std::size_t kHeardMax = 8;    // entries shared
inline constexpr double kPageSeconds = 0.5;
inline constexpr double kGoneSeconds = 20.0;   // not heard for this long: left the plaza

enum class Kind : std::uint8_t { unknown = 0, phone = 1, tablet = 2, laptop = 3, desktop = 4, station = 5 };

inline const char* kind_name(Kind k) {
    switch (k) {
    case Kind::phone: return "phone";
    case Kind::tablet: return "tablet";
    case Kind::laptop: return "laptop";
    case Kind::desktop: return "desktop";
    case Kind::station: return "station";
    default: return "device";
    }
}
inline Kind kind_named(const std::string& s) {
    for (int i = 1; i <= 5; ++i)
        if (s == kind_name((Kind)i)) return (Kind)i;
    if (s == "pc") return Kind::desktop;
    return Kind::unknown;
}

struct Card {
    std::string name;
    Kind kind = Kind::unknown;
    avatar::PersonLook look;
    bool serves = false;   // hosts or is a station
    int tier = 0;          // reliability: 0 unknown, 1 occasional, 2 scheduled, 3 dependable, 4 always
    int tx_1m = 0;         // what a receiver reads at one metre, dBm; 0 = not said
};

/* ── ids ─────────────────────────────────────────────────────────────────── */

inline std::string hex_of(const std::string& bytes) {
    static const char* hx = "0123456789abcdef";
    std::string s;
    for (unsigned char c : bytes) s += hx[c >> 4], s += hx[c & 15];
    return s;
}
inline std::string bytes_of_hex(const std::string& h) {
    std::string out;
    auto v = [](char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; };
    for (std::size_t i = 0; i + 1 < h.size(); i += 2) {
        const int a = v(h[i]), b = v(h[i + 1]);
        if (a < 0 || b < 0) return {};
        out += (char)(a * 16 + b);
    }
    return out;
}

/* a name cut to at most n bytes without splitting a UTF-8 character */
inline std::string cut_utf8(const std::string& s, std::size_t n) {
    if (s.size() <= n) return s;
    std::size_t k = n;
    while (k > 0 && ((unsigned char)s[k] & 0xC0) == 0x80) --k;
    return s.substr(0, k);
}

/* ── sending: the pages of my beacon, in turn ─────────────────────────────── */

class Beacon {
  public:
    Beacon() = default;
    /* `sid` is four random bytes, made when the app opens. */
    explicit Beacon(std::string sid) : sid_(std::move(sid)) { sid_.resize(4, '\0'); }

    void set_card(const Card& c) {
        card_ = c;
        card_.name = cut_utf8(c.name, kNameMax);
    }
    /* my nearest, strongest first: (session id hex, at least 6 chars; dBm) */
    void set_heard(std::vector<std::pair<std::string, int>> heard) {
        std::sort(heard.begin(), heard.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
        if (heard.size() > kHeardMax) heard.resize(kHeardMax);
        heard_ = std::move(heard);
    }
    const std::string& sid() const { return sid_; }
    std::string sid_hex() const { return hex_of(sid_); }

    /* the pages, in the order they go out */
    std::vector<std::string> pages() const {
        std::vector<std::string> out;
        out.push_back(page(0, who()));
        const std::size_t name_pages = (card_.name.size() + 7) / 8;
        for (std::size_t i = 0; i < name_pages && i < 3; ++i) out.push_back(page((int)(1 + i), card_.name.substr(i * 8, 8)));
        for (std::size_t i = 0; i * 2 < heard_.size() && i < 4; ++i) {
            std::string b;
            for (std::size_t j = i * 2; j < i * 2 + 2 && j < heard_.size(); ++j) {
                std::string id = bytes_of_hex(heard_[j].first.substr(0, 6));
                id.resize(3, '\0');
                b += id;
                b += (char)(std::int8_t)std::clamp(heard_[j].second, -127, 0);
            }
            out.push_back(page((int)(8 + i), b));
        }
        return out;
    }
    /* the next page to put on the air (round and round) */
    std::string next() {
        const auto p = pages();
        if (p.empty()) return {};
        return p[turn_++ % p.size()];
    }

  private:
    std::string who() const {
        std::string b(8, '\0');
        b[0] = (char)card_.kind;
        b[1] = (char)card_.look.head;
        b[2] = (char)card_.look.shirt;
        b[3] = (char)card_.look.pattern;
        b[4] = (char)card_.look.pattern_color;
        const int heard_pages = (int)std::min<std::size_t>(4, (heard_.size() + 1) / 2);
        b[5] = (char)((card_.serves ? 1 : 0) | ((std::clamp(card_.tier, 0, 4) & 7) << 1) | (heard_pages << 4));
        b[6] = (char)card_.name.size();
        b[7] = (char)(std::int8_t)std::clamp(card_.tx_1m, -127, 0);
        return b;
    }
    std::string page(int type, std::string body) const {
        body.resize(8, '\0');
        std::string p;
        p += (char)((kVersion << 4) | (type & 15));
        p += sid_;
        p += body;
        return p;
    }
    std::string sid_ = std::string(4, '\0');
    Card card_;
    std::vector<std::pair<std::string, int>> heard_;
    std::size_t turn_ = 0;
};

/* ── hearing: pages back into cards ───────────────────────────────────────── */

struct Heard {
    std::string sid;      // 8 hex
    std::string peer;     // the radio's handle for it (an address that may rotate)
    Card card;
    bool have_who = false;
    std::string name_parts[3];
    bool have_name[3] = {false, false, false};
    std::map<std::string, int> hears;  // 6 hex (a session id's first three bytes) -> dBm
    std::map<int, double> hears_page_at;  // page type -> when it last came (a page that stops coming is dropped)
    std::map<int, std::vector<std::string>> hears_page_ids;
    double first = 0, last = 0;
    int last_rssi = 0;

    /* The card is whole when the who page and every name page it promised came. */
    bool complete() const { return name_complete(); }
    bool name_complete() const {
        if (!have_who) return false;
        const std::size_t need = (name_len + 7) / 8;
        for (std::size_t i = 0; i < need && i < 3; ++i)
            if (!have_name[i]) return false;
        return true;
    }
    std::size_t name_len = 0;
};

/* One page in. False when it is not a plaza page (a wrong version, a wrong
 * size): it is ignored, never half-read. */
struct Page {
    int type = -1;
    std::string sid;  // 8 hex
    std::string body; // 8 bytes
};
inline bool parse_page(const std::string& bytes, Page& out) {
    if (bytes.size() != kPageBytes) return false;
    const unsigned char h = (unsigned char)bytes[0];
    if ((h >> 4) != kVersion) return false;
    out.type = h & 15;
    if (!(out.type <= 3 || (out.type >= 8 && out.type <= 11))) return false;
    out.sid = hex_of(bytes.substr(1, 4));
    if (out.sid == "00000000") return false;
    out.body = bytes.substr(5, 8);
    return true;
}

class Hearing {
  public:
    /* A beacon heard: `peer` the radio's handle, `rssi` its strength. Returns
     * the session id it came from, or "" when it was not a plaza page. */
    std::string hear(const std::string& peer, const std::string& bytes, int rssi, double now) {
        Page p;
        if (!parse_page(bytes, p)) return {};
        if (p.sid == mine_) return {};  // my own, echoed
        Heard& h = heard_[p.sid];
        if (h.sid.empty()) h.sid = p.sid, h.first = now;
        h.peer = peer;
        h.last = now;
        if (rssi) h.last_rssi = rssi;
        const std::string& b = p.body;
        if (p.type == 0) {
            const Kind k = (Kind)(unsigned char)b[0];
            h.card.kind = (unsigned char)b[0] <= 5 ? k : Kind::unknown;
            const unsigned char lb[5] = {1, (unsigned char)b[1], (unsigned char)b[2], (unsigned char)b[3], (unsigned char)b[4]};
            avatar::look_from_bytes(lb, 5, h.card.look);
            h.card.serves = (b[5] & 1) != 0;
            h.card.tier = ((unsigned char)b[5] >> 1) & 7;
            if (h.card.tier > 4) h.card.tier = 0;
            const std::size_t len = std::min<std::size_t>((unsigned char)b[6], kNameMax);
            if (len != h.name_len) {  // a new name: what came of the old one is stale
                for (int i = 0; i < 3; ++i) h.have_name[i] = false;
                h.name_len = len;
            }
            /* how many pages of what they hear follow: a page past it was dropped */
            const int heard_pages = ((unsigned char)b[5] >> 4) & 7;
            for (auto pt = h.hears_page_ids.begin(); pt != h.hears_page_ids.end();) {
                if (pt->first >= 8 + heard_pages) {
                    for (const auto& id : pt->second) {
                        bool elsewhere = false;
                        for (const auto& [t, v] : h.hears_page_ids)
                            if (t < 8 + heard_pages && std::find(v.begin(), v.end(), id) != v.end()) elsewhere = true;
                        if (!elsewhere) h.hears.erase(id);
                    }
                    h.hears_page_at.erase(pt->first);
                    pt = h.hears_page_ids.erase(pt);
                } else {
                    ++pt;
                }
            }
            h.card.tx_1m = (std::int8_t)b[7];
            if (h.card.tx_1m < -100 || h.card.tx_1m > -20) h.card.tx_1m = 0;
            h.have_who = true;
        } else if (p.type >= 1 && p.type <= 3) {
            h.name_parts[p.type - 1] = b;
            h.have_name[p.type - 1] = true;
        } else {  // 8..11: what they hear
            std::vector<std::string> ids;
            for (int j = 0; j < 2; ++j) {
                const std::string id = hex_of(b.substr(j * 4, 3));
                const int dbm = (std::int8_t)b[j * 4 + 3];
                if (id == "000000" || dbm == 0) continue;
                h.hears[id] = dbm;
                ids.push_back(id);
            }
            /* an entry the same page no longer carries was dropped by them */
            for (const auto& old : h.hears_page_ids[p.type])
                if (std::find(ids.begin(), ids.end(), old) == ids.end()) {
                    bool elsewhere = false;
                    for (const auto& [t, v] : h.hears_page_ids)
                        if (t != p.type && std::find(v.begin(), v.end(), old) != v.end()) elsewhere = true;
                    if (!elsewhere) h.hears.erase(old);
                }
            h.hears_page_ids[p.type] = ids;
            h.hears_page_at[p.type] = now;
        }
        if (h.name_complete()) {
            std::string name;
            const std::size_t need = (h.name_len + 7) / 8;
            for (std::size_t i = 0; i < need && i < 3; ++i) name += h.name_parts[i];
            name.resize(std::min(name.size(), h.name_len));
            h.card.name = clean_name(name);
        }
        return p.sid;
    }

    /* Everyone not heard for kGoneSeconds leaves; pages of what someone hears
     * that stopped coming are dropped. */
    void forget_old(double now) {
        for (auto it = heard_.begin(); it != heard_.end();) {
            if (now - it->second.last > kGoneSeconds) {
                it = heard_.erase(it);
                continue;
            }
            Heard& h = it->second;
            for (auto pt = h.hears_page_at.begin(); pt != h.hears_page_at.end();) {
                if (now - pt->second > kGoneSeconds) {
                    for (const auto& id : h.hears_page_ids[pt->first]) h.hears.erase(id);
                    h.hears_page_ids.erase(pt->first);
                    pt = h.hears_page_at.erase(pt);
                } else {
                    ++pt;
                }
            }
            ++it;
        }
    }
    void forget(const std::string& sid) { heard_.erase(sid); }
    void set_mine(const std::string& sid_hex) { mine_ = sid_hex; }

    const std::map<std::string, Heard>& heard() const { return heard_; }
    /* the full id a 6-hex prefix names (me included), or "" */
    std::string resolve(const std::string& prefix6) const {
        if (mine_.compare(0, 6, prefix6) == 0) return mine_;
        std::string found;
        for (const auto& [sid, h] : heard_)
            if (sid.compare(0, 6, prefix6) == 0) {
                if (!found.empty()) return {};  // two share it: do not guess
                found = sid;
            }
        return found;
    }

    /* Control characters and a stray invalid byte never reach a screen. */
    static std::string clean_name(const std::string& s) {
        std::string out;
        for (std::size_t i = 0; i < s.size(); ++i) {
            const unsigned char c = (unsigned char)s[i];
            if (c == 0) break;
            if (c < 0x20 || c == 0x7F) continue;
            if (c >= 0x80) {  // a whole UTF-8 character, or nothing
                const int n = c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : c >= 0xC0 ? 2 : 0;
                if (n == 0 || i + n > s.size()) continue;
                bool ok = true;
                for (int k = 1; k < n; ++k)
                    if (((unsigned char)s[i + k] & 0xC0) != 0x80) ok = false;
                if (!ok) continue;
                out += s.substr(i, n);
                i += n - 1;
                continue;
            }
            out += (char)c;
        }
        return out;
    }

  private:
    std::string mine_;
    std::map<std::string, Heard> heard_;
};

}  // namespace hormiga::plaza::square
