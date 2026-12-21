/* app/reliability_log.hpp — this device's heartbeat, kept in its profile
 * (okf/concepts/platform/reliability.md §3).
 *
 * Every long-running loop (the window, `lan-stay`, `server run`) calls
 * heartbeat() from the LAN tick; it does something at most once a minute: it
 * reads the clock, the battery, and a fingerprint of the networks this device
 * is on, and folds them into `reliability.json` beside the profile. What it
 * measures is when HORMIGA runs here, which is what a member who wants to sync
 * with this device cares about, not when the machine is powered.
 *
 * The fingerprint is a hash held in memory only: the file records THAT the
 * network changed, never which one. Nothing here leaves the device.
 *
 * Never blocks and never fails loudly: a file it cannot write is a ledger
 * that misses a minute, not an app that stops. `HORMIGA_RELIABILITY=off`
 * turns it off (a test harness that should not touch the real profile). */
#pragma once

#include "domain/reliability.hpp"
#include "voidmaiz/scene.hpp"

#include <filesystem>
#include <string>

namespace hormiga::reliability {

std::filesystem::path ledger_file();  // <profile dir>/reliability.json
bool load(Ledger& out, std::string* error = nullptr);  // a missing file is an empty ledger
bool save(const Ledger& L, std::string* error = nullptr);

/* At most once a minute does anything; cheap otherwise. */
void heartbeat();
/* This process is stopping cleanly: the gap that follows is a shutdown. */
void clean_stop();
/* A link was accepted and proved the room. From an address beyond the LAN,
 * that is the proof this device can be reached from the internet (reach 1):
 * how a person learns their forwarded port works. The address is not kept. */
void note_inbound(const std::string& from_address);
/* This device tried to reach a server (phase 2): `id` its link fingerprint,
 * `kind` "station" | "lan" | "radio". Kept in reliability_seen.json, beside
 * the ledger, and never sent anywhere. */
void note_seen(const std::string& id, const std::string& kind, bool ok);
std::filesystem::path observations_file();  // <profile dir>/reliability_seen.json
bool load(Observations& out, std::string* error = nullptr);
/* This device's view of one server, for a screen: "reached 3 min ago",
 * "not reached for 26 h (41 tries)". "" when it was never tried. */
std::string seen_sentence(const std::string& id);
/* What `server run` knows about how members reach it: it has a name they
 * dial, and the person said its port is forwarded or public. */
void declare_reach(bool station_line, bool forwarded);

int local_utc_offset(std::int64_t now);  // seconds east of UTC, now
std::string today();                      // the local date, YYYY-MM-DD ("" if the clock cannot say)

/* ── publishing (phase 3, domain/reliability_graph.hpp) ──────────────────────
 * What this device serves as: "station" while `server run` runs (it always
 * publishes), "host" when its person turned publishing on (`reliability
 * publish on`, a file in the profile, outside every database), "" otherwise:
 * a personal device publishes nothing (Q199). */
std::string serves();
bool set_publish(bool on, std::string* error = nullptr);
/* Whether a station also publishes its `schedule` ("weekdays 9-17"). Off by
 * default and true only while it serves as a station: a laptop that runs
 * `server run` is a station too, and its hours are its person's routine
 * (Fruta threat models, 2026-12-20). `reliability publish hours on|off`. */
bool publishes_hours();
bool set_publish_hours(bool on, std::string* error = nullptr);
/* The commands that bring this device's published reliability in step in the
 * `network` mantle: publish when it serves, withdraw when it does not. Only
 * what changed; empty when nothing did, or when its profile rune is not
 * there yet, unless `being_created` says the batch these follow makes it. */
std::vector<std::string> publish_commands(const maiz::Scene& network, const std::string& fingerprint,
                                          bool being_created = false);

/* ── station lines, ranked (phase 4, reliability §6) ──────────────────────────
 * This database's station lines, best first by the ladder: this device's own
 * record of each first, then what each station publishes about itself (a
 * claim, §5 rule 7), then success. A line is matched to the profile its
 * station publishes by its pinned key (`p-` and the key's first 12 hex); a
 * line with only a fingerprint has nothing to match. `published` is a
 * sentence ("publishes: dependable"), or "" when nothing is published. */
struct StationLineRef {
    std::string fingerprint;  // the line's, as `reliability_seen.json` keys it
    std::string public_key;   // as the line holds it: 32 bytes, "" when only a fingerprint was given
};
struct StationRank {
    std::size_t index = 0;  // into the lines given
    std::string published;
};
std::vector<StationRank> rank_stations(const maiz::Scene& network, const std::vector<StationLineRef>& lines);

/* `voidhormiga-cli reliability [show|seen|summary|publish [hours] [on|off]|forget] [--json]`. */
int run_cli(int argc, char** argv);

}  // namespace hormiga::reliability
