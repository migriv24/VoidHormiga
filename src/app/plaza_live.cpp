/* app/plaza_live.cpp — see plaza_live.hpp. */
#include "app/plaza_live.hpp"

#include "app/lan_share.hpp"   // LanRuntime: the profile, the radio
#include "app/app_internal.hpp"
#include "render/avatar.hpp"   // person_seed
#include "sync/peer.hpp"       // kem_fingerprint_of: the pin a look is grown from

#include "voidhammer/radio.hpp"

#ifdef HORMIGA_HAVE_LOCATE
#include "voidbuzz/locate.hpp"
#endif

#include <sodium.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <map>
#include <memory>

namespace hormiga::plazalive {

namespace {

namespace sq = hormiga::plaza::square;
using Clock = std::chrono::steady_clock;

constexpr double kRefDefault = -59.0;  // dBm at one metre, when nobody says
constexpr double kPathLoss = 2.2;
constexpr std::size_t kDrawn = 24;     // a screenful (plaza §3: "a crowd is not a reason to stop working")

double secs() {
    static const auto t0 = Clock::now();
    return std::chrono::duration<double>(Clock::now() - t0).count();
}

double meters_of(double rssi, double ref) {
    return std::clamp(std::pow(10.0, (ref - rssi) / (10.0 * kPathLoss)), 0.3, 40.0);
}

double angle_of(const std::string& id) {
    std::uint64_t h = 1469598103934665603ull;
    for (unsigned char c : id) h = (h ^ c) * 1099511628211ull;
    return (double)(h % 100000) / 100000.0 * 6.283185307179586;
}

/* What a receiver reads at one metre: the beacon's own word ("tx=<dBm>", the
 * advertised power, from which one metre is about 41 dB less), then the card's,
 * then the usual phone. Kept inside what phones actually do. */
double ref_of(const maiz::RadioEvent& e, const sq::Card& c) {
    if (e.detail.rfind("tx=", 0) == 0) {
        const int tx = std::atoi(e.detail.c_str() + 3);
        if (tx > -40 && tx < 20) return std::clamp(tx - 41.0, -75.0, -40.0);
    }
    if (c.tx_1m) return std::clamp((double)c.tx_1m, -75.0, -40.0);
    return kRefDefault;
}

struct State {
    bool on = false, asking = false;
    double asked_check = 0;
    std::string sid4;  // four random bytes, this session's
    sq::Beacon beacon;
    sq::Hearing hearing;
#ifdef HORMIGA_HAVE_LOCATE
    std::unique_ptr<voidbuzz::locate::Square> engine;
#endif
    /* the fallback: my own reading per device, smoothed (and what the
     * beacon says I hear in either build) */
    std::map<std::string, double> avg, avg_t, ref;
    std::vector<maiz::RadioEvent> pending;
    bool polled = false;
    double next_page = 0, next_solve = 0, card_at = -1e9;
    sq::Card card;
    std::vector<Person> people;
    std::size_t heard = 0;
    std::string status;
};

State& S() {
    static State s;
    return s;
}

maiz::RadioPlatform* platform(HormigaApp& app) { return LanRuntime::radio_platform(app); }

std::string my_pin(HormigaApp& app) {
    const auto& me = LanRuntime::of(app).me;
    return me.kem_public.empty() ? std::string() : hormiga::sync::kem_fingerprint_of(me.kem_public);
}

void go_on(HormigaApp& app) {
    State& s = S();
    s.sid4.assign(4, '\0');
    do {
        randombytes_buf(s.sid4.data(), 4);
    } while (s.sid4 == std::string(4, '\0'));
    s.beacon = sq::Beacon(s.sid4);
    s.hearing = sq::Hearing();
    s.hearing.set_mine(s.beacon.sid_hex());
#ifdef HORMIGA_HAVE_LOCATE
    s.engine = std::make_unique<voidbuzz::locate::Square>(s.beacon.sid_hex());
#endif
    s.avg.clear(), s.avg_t.clear(), s.ref.clear(), s.pending.clear(), s.people.clear();
    s.on = true;
    s.asking = false;
    s.next_page = s.next_solve = 0;
    s.card_at = -1e9;
    s.status = "On the plaza: anyone with Hormiga near you can see your name and figure";
    (void)app;
}

/* my readings of others, strongest first, for my beacon to share */
std::vector<std::pair<std::string, int>> my_readings(State& s, double now) {
    std::vector<std::pair<std::string, int>> out;
#ifdef HORMIGA_HAVE_LOCATE
    if (s.engine)
        for (const auto& l : s.engine->links(now)) {
            const std::string& me = s.engine->self();
            if (l.a != me && l.b != me) continue;
            out.push_back({l.a == me ? l.b : l.a, (int)std::lround(l.rssi_dbm)});
        }
    if (s.engine) return out;
#endif
    for (const auto& [sid, v] : s.avg) out.push_back({sid, (int)std::lround(v)});
    (void)now;
    return out;
}

void hear(State& s, const maiz::RadioEvent& e, double now) {
    const std::string sid = s.hearing.hear(e.peer, e.bytes, e.rssi, now);
    if (sid.empty() || !e.rssi) return;
    const auto& h = s.hearing.heard().at(sid);
    const double ref = ref_of(e, h.card);
    s.ref[sid] = ref;
    {  // the fallback's average, a half-life of about four seconds
        auto it = s.avg.find(sid);
        if (it == s.avg.end()) {
            s.avg[sid] = e.rssi;
        } else {
            const double dt = std::max(0.0, now - s.avg_t[sid]);
            const double a = 1.0 - std::pow(0.5, dt / 4.0);
            it->second += (a > 0 ? a : 0.05) * (e.rssi - it->second);
        }
        s.avg_t[sid] = now;
    }
#ifdef HORMIGA_HAVE_LOCATE
    if (!s.engine) return;
    s.engine->hear({s.engine->self(), sid, (double)e.rssi, now, ref});
    if (!e.bytes.empty() && ((unsigned char)e.bytes[0] & 15) >= 8)  // a page of what they hear
        for (const auto& [prefix, dbm] : h.hears) {
            const std::string other = s.hearing.resolve(prefix);
            if (!other.empty() && other != sid) s.engine->hear({sid, other, (double)dbm, now, std::nullopt});
        }
#endif
}

void solve(HormigaApp& app, State& s, double now) {
    s.hearing.forget_old(now);
    for (auto it = s.avg.begin(); it != s.avg.end();)
        if (!s.hearing.heard().count(it->first)) {
            s.avg_t.erase(it->first), s.ref.erase(it->first);
#ifdef HORMIGA_HAVE_LOCATE
            if (s.engine) s.engine->forget(it->first);
#endif
            it = s.avg.erase(it);
        } else {
            ++it;
        }
    s.heard = s.hearing.heard().size();
    std::vector<Person> out;
    Person me;
    me.sid = s.beacon.sid_hex();
    me.me = true;
    me.card = my_card(app);
    me.card_whole = true;
    out.push_back(me);
    auto person_of = [&](const std::string& sid) {
        Person p;
        p.sid = sid;
        const auto it = s.hearing.heard().find(sid);
        if (it != s.hearing.heard().end()) {
            p.card = it->second.card;
            p.card_whole = it->second.complete();
            p.seen_ago = std::max(0.0, now - it->second.last);
        }
        if (auto a = s.avg.find(sid); a != s.avg.end()) p.rssi = (int)std::lround(a->second), p.heard_by_me = true;
        return p;
    };
#ifdef HORMIGA_HAVE_LOCATE
    if (s.engine) {
        s.engine->forget_old(now);
        for (const auto& pl : s.engine->solve(now)) {
            if (pl.id == s.engine->self() || !s.hearing.heard().count(pl.id)) continue;
            Person p = person_of(pl.id);
            p.x = pl.x, p.y = pl.y, p.sigma = pl.sigma_m;
            p.heard_by_me = pl.measured_from_me;
            p.meters = std::hypot(pl.x, pl.y);
            out.push_back(std::move(p));
            if (out.size() > kDrawn) break;
        }
        s.people = std::move(out);
        return;
    }
#endif
    /* the fallback: my own distance to each, in a direction of their own */
    std::vector<Person> rest;
    for (const auto& [sid, v] : s.avg) {
        Person p = person_of(sid);
        p.meters = meters_of(v, s.ref.count(sid) ? s.ref[sid] : kRefDefault);
        const double a = angle_of(sid);
        p.x = p.meters * std::cos(a), p.y = p.meters * std::sin(a);
        p.sigma = p.meters * 0.6;
        rest.push_back(std::move(p));
    }
    std::sort(rest.begin(), rest.end(), [](const Person& a, const Person& b) { return a.meters < b.meters; });
    if (rest.size() > kDrawn) rest.resize(kDrawn);
    for (auto& p : rest) out.push_back(std::move(p));
    s.people = std::move(out);
}

}  // namespace

avatar::PersonLook my_look(HormigaApp& app) {
    const auto& me = LanRuntime::of(app).me;
    avatar::PersonLook L;
    if (avatar::look_from_hex(me.look, L)) return L;
    return avatar::look_from_seed(avatar::person_seed(my_pin(app), me.username, me.color));
}

sq::Card my_card(HormigaApp& app) {
    LanRuntime& rt = LanRuntime::of(app);
    sq::Card c;
    c.name = hormiga::profile::display_name(rt.me);
    c.look = my_look(app);
    if (rt.station_mode) {
        c.kind = sq::Kind::station;
    } else if (!rt.me.device.empty()) {
        c.kind = sq::kind_named(rt.me.device);
    } else {
#ifdef __ANDROID__
        c.kind = sq::Kind::phone;
#else
        c.kind = sq::Kind::desktop;
#endif
    }
    c.serves = rt.station_mode;
    return c;
}

bool available(HormigaApp& app) { return platform(app) != nullptr; }
bool on() { return S().on; }

bool start(HormigaApp& app, std::string* why) {
    State& s = S();
    if (s.on) return true;
    maiz::RadioPlatform* r = platform(app);
    if (!r) {
        if (why) *why = "this device has no Bluetooth the plaza can use yet";
        return false;
    }
    switch (r->access(maiz::RadioKind::Ble)) {
    case maiz::RadioAccess::Ready: go_on(app); return true;
    case maiz::RadioAccess::Denied:
        if (why) *why = "Bluetooth was refused: allow Nearby devices for Hormiga in the system's settings";
        return false;
    case maiz::RadioAccess::Unavailable:
        if (why) *why = "this device has no Bluetooth";
        return false;
    default:  // unasked, asking, or switched off: ask (this is a person's tap)
        r->request(maiz::RadioKind::Ble);
        s.asking = true;
        s.asked_check = secs();
        s.status = "Asking for Bluetooth: the plaza shows who is within its reach";
        return true;
    }
}

void stop(HormigaApp& app) {
    State& s = S();
    if (maiz::RadioPlatform* r = platform(app); r && s.on) r->beacon(maiz::RadioKind::Ble, std::string());
    s.on = false;
    s.asking = false;
    s.people.clear();
    s.status = "Off the plaza";
}

void feed(const maiz::RadioEvent& e) {
    State& s = S();
    if (s.on && s.pending.size() < 4096) s.pending.push_back(e);
}

void note_radio_polled() { S().polled = true; }

void tick(HormigaApp& app) {
    State& s = S();
    const double now = secs();
    if (s.asking && now - s.asked_check > 1.0) {
        s.asked_check = now;
        if (maiz::RadioPlatform* r = platform(app)) {
            const auto a = r->access(maiz::RadioKind::Ble);
            if (a == maiz::RadioAccess::Ready) go_on(app);
            else if (a == maiz::RadioAccess::Denied) {
                s.asking = false;
                s.status = "Bluetooth was refused: allow Nearby devices for Hormiga in the system's settings";
            }
        }
    }
    if (!s.on) return;
    maiz::RadioPlatform* r = platform(app);
    if (!r) return;
    if (!s.polled) {  // the LAN's radio loop did not poll this frame: the plaza does
        std::vector<maiz::RadioEvent> ev;
        r->poll(ev);
        for (auto& e : ev) {
            if (e.type == maiz::RadioEvent::Type::beacon) feed(e);
            else if (e.type == maiz::RadioEvent::Type::error) s.status = e.detail;
        }
    }
    s.polled = false;
    for (const auto& e : s.pending) hear(s, e, now);
    s.pending.clear();

    if (now >= s.next_page) {
        s.next_page = now + sq::kPageSeconds;
        if (now - s.card_at > 5.0) {  // a name or look changed meanwhile goes out within seconds
            s.card = my_card(app);
            s.card_at = now;
        }
        s.beacon.set_card(s.card);
        s.beacon.set_heard(my_readings(s, now));
        if (!r->beacon(maiz::RadioKind::Ble, s.beacon.next()))
            s.status = "Could not broadcast over Bluetooth: is it switched on?";
    }
    if (now >= s.next_solve) {
        s.next_solve = now + 1.0;
        solve(app, s, now);
    }
}

Square snapshot() {
    State& s = S();
    Square q;
    q.people = s.people;
    q.on = s.on;
    q.asking = s.asking;
#ifdef HORMIGA_HAVE_LOCATE
    q.engine = true;
#endif
    q.heard = s.heard;
    q.status = s.status;
    q.my_sid = s.on ? s.beacon.sid_hex() : std::string();
    return q;
}

std::optional<Distance> distance(const std::string& a, const std::string& b) {
    State& s = S();
    const double now = secs();
#ifdef HORMIGA_HAVE_LOCATE
    if (s.engine) {
        if (auto d = s.engine->distance(a, b, now)) return Distance{d->meters, d->sigma_m, d->measured};
        return std::nullopt;
    }
#endif
    const std::string me = s.beacon.sid_hex();
    const std::string other = a == me ? b : b == me ? a : std::string();
    if (other.empty() || !s.avg.count(other)) return std::nullopt;
    const double m = meters_of(s.avg[other], s.ref.count(other) ? s.ref[other] : kRefDefault);
    (void)now;
    return Distance{m, m * 0.6, true};
}

}  // namespace hormiga::plazalive
