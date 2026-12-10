/* server/transit.hpp — the station's Reticulum transit (R3 of
 * plans/reticulum-everywhere-2026-12-07.md).
 *
 * One process per station that is the station's Reticulum transport node: it
 * listens on station.json's reticulum.port (every interface when the port is
 * open to the internet, loopback otherwise), dials the upstream entry points,
 * and routes. Each tenant's `server run` dials it on 127.0.0.1, so the
 * organizations on a station reach the network, and members reach them,
 * through one port, one set of caps, and one place that counts what is
 * carried for others. It holds no database and reads no packet: Reticulum
 * seals them, and the transit only moves them.
 *
 * Built into the CLI only (it needs Palabra's node); station.cpp, which the
 * smoke tests build alone, only describes it. */
#pragma once

#include "server/station.hpp"

namespace hormiga::station {

/* Until SIGTERM or SIGINT. Logs to stderr; returns the process's exit code. */
int run_transit(const TransitTarget& t);

}  // namespace hormiga::station
