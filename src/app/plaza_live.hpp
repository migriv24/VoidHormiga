/* app/plaza_live.hpp — the open plaza, live: who is around me, and roughly
 * where (2026-12-20; okf/concepts/sections/plaza.md §3).
 *
 * The author: "the plaza button is meant for 'who is arround me?' and a visual
 * representation of that. a user should be able to scroll around too, their
 * avatar is in the middle of the screen. the distance of the bluetooth signal
 * can more or less be reflected on the plaza itself."
 *
 * WHAT RUNS: this device's beacon (domain/plaza_square.hpp's pages, one every
 * half second, through Void Hammer's radio holiday), and what it hears of
 * others' beacons, put back into cards. The strengths (mine, and what each
 * device says it hears) go to Void Buzz's locate (voidbuzz/locate.hpp), which
 * places everyone relative to me, smoothed and steady. A build without Void
 * Buzz places each person at the distance my own reading says, in a direction
 * of their own: coarser, never wrong about who is nearer.
 *
 * WHEN: from a person's tap (it may show the system's Bluetooth prompt) until
 * the app closes. No ghost mode (the author, 2026-12-20): while it is on, the
 * device is visible to anyone with Hormiga near it. It shows nothing but the
 * card (plaza_square.hpp says what is never in it).
 *
 * One plaza per process; the GUI thread (or the CLI's only thread) only. */
#pragma once

#include "domain/look.hpp"
#include "domain/plaza_square.hpp"

#include <optional>
#include <string>
#include <vector>

struct HormigaApp;
namespace maiz {
struct RadioEvent;
}

namespace hormiga::plazalive {

struct Person {
    std::string sid;          // this session's id, 8 hex (changes when they reopen the app)
    bool me = false;
    plaza::square::Card card;
    bool card_whole = false;  // the name has arrived
    double x = 0, y = 0;      // metres, me at (0, 0)
    double sigma = 0;         // how unsure the place is, metres
    bool heard_by_me = false; // my own radio hears them (not only a neighbour)
    int rssi = 0;             // my smoothed reading, dBm (0 = not mine)
    double meters = 0;        // from me, as placed
    double seen_ago = 0;      // seconds since a page of theirs arrived
};

struct Square {
    std::vector<Person> people;  // me first, then nearest first
    bool on = false;             // my beacon is on the air
    bool asking = false;         // the permission prompt is up
    bool engine = false;         // Void Buzz's locate places them (else the fallback)
    std::size_t heard = 0;       // devices heard in all (more than drawn when crowded)
    std::string status;          // a sentence for a person
    std::string my_sid;
};

struct Distance {
    double meters = 0, sigma = 0;
    bool measured = false;  // a link someone measured; false = read off the layout
};

/* A radio the plaza can use, in this build, on this device. */
bool available(HormigaApp& app);
/* From a person's tap: asks for Bluetooth if it must, then goes on the air.
 * False with `why` when it cannot (no radio, refused). */
bool start(HormigaApp& app, std::string* why = nullptr);
void stop(HormigaApp& app);
bool on();
/* Every frame (cheap when off). */
void tick(HormigaApp& app);
/* A beacon the LAN's radio loop took off the radio (lan_radio.cpp hands them
 * over, so one poll serves both). */
void feed(const maiz::RadioEvent& e);
/* Did the LAN's radio loop poll the radio this frame? Then the plaza does not. */
void note_radio_polled();

Square snapshot();
std::optional<Distance> distance(const std::string& a, const std::string& b);
/* The card this device shows (from the profile). */
plaza::square::Card my_card(HormigaApp& app);
/* My look: the profile's, or grown from my pin when I never chose. */
avatar::PersonLook my_look(HormigaApp& app);

}  // namespace hormiga::plazalive
