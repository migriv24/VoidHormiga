---
type: Concept
title: The station — Hormiga Server, and Hormiga as a host for websites
description: "A station is a member that never sleeps and has an address (the OKF's reserved device: station). It does two jobs with different trust: it keeps one organization's database in sync for members in other places (custody: one process, one OS user, one port per organization), and it hosts websites, which are public, so one station can host many organizations' sites. Every step is a CLI verb for a person and an agent alike. What is built on 2026-12-05, what is not, and the decisions still open."
tags: [status:current, audience:all, confidence:asserted]
timestamp: 2026-12-05T00:00:00Z
---

# What a station is

A station is **a member that never sleeps and has an address**. It runs
`voidhormiga-cli server run`, under systemd, on a Linux machine: a VPS, a mini
PC at the office, a Raspberry Pi. It is what lets members in different states
work on one database, and what lets an organization host its website on a
machine it controls. The [network posture](/concepts/foundation/network-posture.md)
is why it exists: local first and a mesh by design, with the internet a
supported path.

It does **two jobs, and they have different trust**:

| job | what is at stake | who may share one station |
|---|---|---|
| keeping a database in sync (custody `host`) | everything the organization shares with its members | **one organization per process, per OS user, per state folder, per port.** Several organizations on one machine are kept apart by the operating system, not only by our code. Host mode only on a station the organization runs for itself or chose deliberately ([Q148](/developer_questions.md)) |
| hosting websites (custody `none`) | nothing private: a published site is public | **many organizations.** Each site has its own folder, releases and domains; Caddy serves them all |

A third custody, `blind` (seeding sealed objects the station cannot open), is
reserved for Void Palabra's authored deltas
(`plans/internet-and-trust-2026-12-03.md` §3). It is a value in the
configuration and nothing else yet.

**How much a station can be counted on is measured, not assumed**
([reliability](/concepts/platform/reliability.md), 2026-12-19): a station is a device whose role is holder or
reference point, and "reliable" is its measured tier, dependable or always.
A station that keeps going down is an unreliable server: `server status` and
`server doctor` say so (built 2026-12-19), as a warning, never a refusal.

An organization on a station is a **tenant**: a name (`[a-z0-9-]`), a sync
port, a [profile](#profiles), a custody setting, and its sites.

# One surface for a person and an agent

The Void Core idea, applied to a machine: **setup is a transcript of verbs.**
Every verb prints what it does, has `--json`, and refuses a step that a person
must take. `voidhormiga-cli server guide` prints the whole transcript:

```sh
voidhormiga-cli server tenant add ourorg --custody host     # or --custody none: websites only
voidhormiga-cli server site add ourorg/www ourorg.example www.ourorg.example
voidhormiga-cli server plan                                  # what install will do; changes nothing
sudo voidhormiga-cli server install                          # users, folders, units, Caddy, firewall
voidhormiga-cli server site publish ourorg/www ./site        # a new release, swapped in atomically
voidhormiga-cli server site rollback ourorg/www              # the previous one again
voidhormiga-cli server doctor                                # every check, each failure with its fix
```

**The lines an agent does not cross alone**, enforced by the CLI where it can be:

- **custody**: `install` asks at a terminal before a machine holds a
  database, and without a terminal refuses unless `--accept-custody` is given
  (an agent asks the person first);
- **DNS**, set at the registrar by a person (the doctor says which record);
- **the short code** of a join, read off a screen by a person;
- **secrets**, never an argument: read from a terminal or a file.

`--root <dir>` (or `HORMIGA_STATION_ROOT`) puts every path under one folder.
That is how the tests run, and how somebody tries a station without root.

# What install writes

| what | where |
|---|---|
| configuration (the one file a person edits, through `server set`) | `/etc/voidhormiga/station.json` |
| each organization's state: profile, keyring, replica, database | `/var/lib/voidhormiga/<tenant>/`, mode 0700, owned by `hormiga-<tenant>` |
| websites | `/var/www/voidhormiga/<tenant>/<site>/releases/<UTC time>/`, `current`, `current.txt` |
| binaries | `/opt/voidhormiga/<version>/`, `current` (update = swap, rollback = swap back) |
| the service | `voidhormiga@.service` (one template) and `voidhormiga@<tenant>.service.d/profile.conf` |
| Caddy | `/etc/caddy/conf.d/voidhormiga.caddy` and one absolute `import` line in the Caddyfile |
| firewall | `ufw allow 80,443/tcp` and each held database's sync port, only if ufw is on |

The unit is hardened as far as systemd allows a process that needs its own
folder and the network and nothing else: `ProtectSystem=strict`,
`ReadWritePaths` its own folder only, no capabilities, `NoNewPrivileges`,
`RestrictAddressFamilies`, `Type=notify` with a watchdog fed over
`$NOTIFY_SOCKET` (twenty lines, no libsystemd).

**Caddy serves the websites; Hormiga never runs an internet-facing HTTP
server.** Caddy is in Ubuntu's archive and fetches certificates by itself. It
is the operator's system, not a dependency of Hormiga (ground rule 5).

# On Windows (2026-12-18)

The author: Hormiga Server is for Linux and Windows. The station is the same
program on both; what differs is the supervisor and the paths
(`server/station_windows.cpp`).

| what | where, on Windows |
|---|---|
| configuration | `%ProgramData%\voidhormiga\station.json` (read by all, written by SYSTEM and Administrators) |
| each organization's state | `%ProgramData%\voidhormiga\state\<tenant>\` (SYSTEM and Administrators, plus that organization's service) |
| websites | `%ProgramData%\voidhormiga\www\<tenant>\<site>\` |
| binaries | where the installer put them: the services run the installed `voidhormiga-cli.exe`, and the installer's update replaces it in place |
| the service | one per organization that holds a database: `voidhormiga-<tenant>`, `sc.exe` with start auto, as **LocalService** with its own service SID (`sidtype unrestricted`), let into its own folder only, restarted by the SCM on failure (5 s, 30 s, 60 s) |
| Caddy | `%ProgramData%\voidhormiga\caddy\voidhormiga.caddy`; Caddy is the person's to install and run, importing that file |
| firewall | `netsh advfirewall` rules for each held database's sync port, and 80/443 |

`server install` runs in an administrator terminal; custody is still a
person's decision (Q148). `server run --service <name>` is what the SCM
starts: the process hands itself to the SCM, `notify()` reports to the SCM as
it reports to systemd on Linux (READY is running, STOPPING is stop pending),
and the SCM's Stop sets the stop flag SIGTERM sets, so the last write happens
the same way. Started any other way, `--service` refuses at once. The memory
and CPU limits of a profile are systemd's; on Windows only its link and
handshake counts apply. `server plan --for windows` prints the Windows plan
from any machine. **Not yet run under a real Service Control Manager**: that
needs an elevated terminal, and the first one is the author's.

# Profiles

`voidhormiga-cli server profiles` prints them; `server set tenant.<t>.profile`
chooses. Memory is enforced by systemd, so a tenant that misbehaves is slowed
(`MemoryHigh`) and then stopped (`MemoryMax`) without touching its neighbours.

| profile | for | memory | links | handshakes at once | site quota |
|---|---|---|---|---|---|
| tiny | a Pi, an old laptop | 96M / 128M | 8 | 8 | 100 MB |
| small (default) | a mini PC, a small VPS | 192M / 256M | 32 | 32 | 500 MB |
| large | a VPS for a big organization | 768M / 1G | 256 | 128 | 4 GB |

**Which one a machine suggests:** `voidhormiga-cli server probe [--folder DIR]
[--storage PCT] [--always-on] [--dedicated] [--shared] [--json]` reads the
cores, memory, the disk under the folder, a battery, and the system's version
and architecture (never a host or user name), and suggests a profile and how
much storage to offer: tiny under 2 GiB or with two cores or fewer, large from
8 GiB and four cores on a dedicated machine, small otherwise; a battery earns a
note that members should not count on it alone. It needs no `station.json`, so
it is the first thing to run on a machine that may become a station, and the
welcome wizard's first page (R4 of `plans/reticulum-everywhere-2026-12-07.md`).

The research behind the numbers (Syncthing's low default priority, Jellyfin
moving heavy work off the server) is in `plans/internet-and-trust-2026-12-03.md`
§4. **The heavy work stays on members' machines**: they render the site and
the station stores and serves it.

# Members reach the station by a line, not a beacon

Across states there is no network in common, so there is no beacon to hear. A
member's device keeps, for each database, a list of the stations it can reach
(`stations.txt` in that database's keyring):

```
ourorg.example:47734 <the station's public key, 64 hex> pq=<its post-quantum key fingerprint, 32 hex> [label]
```

`server run` prints that line when it starts. A member adds it once:
`voidhormiga-cli --allow-effects=lan-station effect lan-station add ourorg.example:47734 <key> pq=<pq key>` (or in the app, when that
screen exists). The line is a fact about one device, so it is never stored in
the database.

- **Whoever has no address dials whoever has one**, whatever the fingerprints
  say: a station cannot dial a member behind a home router. A station never
  dials, and nobody dials a station by the LAN rule, because two dials for one
  pair refuse each other.
- **The whole key is pinned.** A fingerprint is 64 bits: enough to read aloud
  across a room, thin for an address that crosses DNS. With the key in the line,
  nothing but that key is accepted. A fingerprint-only line works and warns.
- **And, since 2026-12-08, its post-quantum key.** The ruling that elliptic
  curves may fall makes the X25519 key a name rather than a proof: whoever can
  break X25519 can claim it. The `pq=` word pins the X-Wing key the station
  proves in every handshake (protocol 3, [security](/concepts/platform/security.md)
  §4a). A line without it works, as an older Hormiga's does, and warns; an
  older Hormiga reads the word as part of the label.
- **Backoff**: a station that cannot be reached is tried again after 5 s, then
  10, 20 … up to five minutes.
- **Keepalive**: member links ask the OS for TCP keepalive (first probe after
  25 s idle), so home and mobile NAT does not forget an idle link.
- Members and the station still prove the room on every link (`prove_room`),
  exactly as two members on one Wi-Fi do.

**Who the station lets in** ([Q158](/developer_questions.md)): the members
registry is per device and does not travel, so a station that admitted only its
own copy's fingerprints would refuse everyone who joined through another
member. So a station admits **any device that proves the room and is not marked
left** in its copy (`admit room`, the default). That is the boundary that
already holds today, because the room key is what admits a device.
`admit registry` restores the stricter rule.

# The listener, rebuilt for the internet

Until 0.5.2 the member listener bound, accepted one connection, closed and bound
again, and ran the handshake on its own thread with no deadline. On a public
address, one silent connection (a scanner, a phone that lost signal) held the
port until a restart (station review B1, B2). Now (`sync/peer.hpp`,
`Listener`, `Accepted`, `Session::adopt`):

- one socket, bound once, dual-stack where the system has IPv6;
- the listener only accepts; each handshake runs on its own thread with a
  five-second deadline;
- slots are capped in total and per address, and a connection over a cap is
  closed before a byte is read;
- dialing takes a **name** (a station has a domain), IPv4 or IPv6, with a
  five-second connect deadline and a five-second greeting deadline.

# Bringing the database to the station

Until the reverse share exists (station review §3.3), the join that already
exists carries it, through an SSH tunnel the admin opens from their own
computer: the admin shares as usual, the station joins `127.0.0.1` through the
tunnel, and **a person compares the short codes** on both ends. The join
writes a `.miga`; `server adopt <tenant> <file.miga>` unpacks it beside the
bundle (where the room key and members list that came with it already are)
and records it as the tenant's database. Then a restart. `server guide` prints
the commands.

# Verified, and not

| | state |
|---|---|
| configuration, validation of every name that reaches a shell, a path or Caddy | **tested** (`station_smoke`) |
| site publish, the swap, rollback, pruning, links never followed, `.git` never published | **tested**; on Windows through the copy fallback (no symlinks), on Linux through the symlink rename |
| the install plan, the unit, the drop-in, the Caddy file | **tested as text**; **not yet run on a real Ubuntu machine** |
| the listener: silence, caps, a name, IPv6 | **tested** (`sync_smoke`, loopback) |
| a member syncing through a station: join, `server adopt`, `server run`, `lan-station add`, an edit landing in the station's state file | **verified on one machine over loopback** (2026-12-06, a script; not yet in the suite) |
| two members syncing through a station across the internet | **not yet**: needs two machines and a station |
| `libGL.so.1` on Ubuntu Server minimal (B5) | **not checked**; install installs `libgl1` until a server build without the window library exists |

# The station on Reticulum (2026-12-07)

The author ruled that Reticulum is the network
([network posture](/concepts/foundation/network-posture.md), Q114). For a station
that changes how it is reached, not what it is: **a station is a destination,
not an address.** Members reach it through whatever reaches the network: the
LAN, a radio, or a TCP connection to an entry point. A station behind a router
dials out and is reachable from anywhere; with an open port it is also an entry
point for others, capped.

**One transit per station.** Void Palabra's node is one per process and every
organization on a station is its own process, so they cannot share a port. So
`voidhormiga-cli server transit` (unit `voidhormiga-transit`, its own dynamic
user and state folder) is the station's Reticulum transport node: it listens on
`reticulum.port`, on every interface when `reticulum.open` is yes and on
loopback otherwise, dials the upstream `reticulum.entry_points`, and routes.
Each organization's `server run` dials it on `127.0.0.1`. One port, one place
for the caps, one count of what is carried:

```sh
voidhormiga-cli server set reticulum.port 4965
voidhormiga-cli server set reticulum.entry_points "entry.example.net:4242"
voidhormiga-cli server set reticulum.open yes          # only once the port is forwarded or public
voidhormiga-cli server set reticulum.rate 2000000      # bytes a second taken in from the internet
voidhormiga-cli server set reticulum.month 200000000000
sudo voidhormiga-cli server install                     # writes and starts voidhormiga-transit
```

**What the transit enforces**, on every connection from the internet (the
station's own organizations, on loopback, are exempt): the connection caps
(64 in all, 4 per address, the longest-silent giving way when full); an
**ingress gate** (`sync/ingress`) at the reference's own per-interface
thresholds: announces 3 a second on a connection under two hours old and 10
after, a 15 s penalty after a drop, path requests 3 and 8 a second, announces
past 128 hops dropped, and IFAC-flagged packets dropped, since no interface here
uses IFAC; and the **meter** (`sync/meter`): when the rate or the month is
spent, connections are left unread and TCP slows the senders, so nothing is
dropped and nothing grows. Every minute it logs, and tells systemd, how many
connections it has, what it took in, and what it refused.

**Verified (2026-12-07):** `hormiga_station_rns`: a station's organization and
a member sync with LAN presence off on both sides and no station line, through
the transit alone, on loopback. Not yet verified: two machines through a public
entry point (a laptop on a phone's hotspot, a desktop station), and the
partition test. A station's destination is not yet carried in the database as
its profile ([Q166](/developer_questions.md)); members reach it today because
both sides hold the room.

The phases: `plans/reticulum-everywhere-2026-12-07.md`.

# A laptop or a desk as a host (2026-12-19)

The author: *"i'm going to get ready for port forwarding on this device soon,
and will want hormiga server to host my personal database from my laptop.
though of course, the laptop isn't very reliable. i also have a PC."* A
station need not be a machine that never sleeps. Any machine that runs `server
run` is one, and how much members can count on it is measured
([reliability](/concepts/platform/reliability.md)), not assumed. So a laptop is
a server whose tier will say *occasional* or *scheduled*, and a desk PC that
stays on may earn *dependable*. A station publishes that tier and its six numbers into
the database it holds (reliability §4, since 2026-12-20), never its address,
and its hours only if its person runs `voidhormiga-cli reliability publish
hours on`: on a laptop, a station's hours are its person's routine.

**One machine, two copies, two identities.** On a laptop that also runs the
app, the server keeps its own copy of the database and its own profile under
the organization's folder, and the app syncs with it like any member. The two
are never one file written by two programs. Since 2026-12-19 `server run` uses
that profile in a terminal too, not only as a service. Before, a `server run`
in a terminal took the person's own profile, and with it the app's key. The
transcript, with `--root` keeping everything in a folder the person owns (no
administrator needed):

```sh
R=~/hormiga-host     # or %LOCALAPPDATA%\hormiga-host on Windows
voidhormiga-cli server --root $R tenant add personal --custody host
# the app shares (Share database > Share over local network); the server joins it on this machine:
HORMIGA_PROFILE_DIR=$R/var/lib/voidhormiga/personal/profile \
  voidhormiga-cli effect lan-join 127.0.0.1 47733 $R/var/lib/voidhormiga/personal/db
#   a person compares the two short codes and presses Allow
voidhormiga-cli server --root $R adopt personal $R/var/lib/voidhormiga/personal/db/<name>.miga
voidhormiga-cli server --root $R run      # prints the line members add; stop with Ctrl+C
```

(With `--root` the layout is the Linux one under that folder, on every system.)

**Being reached, quietly (Q198).** There are two ways, and the quieter is the
default:

1. **By destination, with no port forwarded.** The server dials a Reticulum
   entry point and is reached through the mesh by members who hold the room
   ([network posture](/concepts/foundation/network-posture.md)). Nobody learns
   its address. Its reach measures 0.5. The entry point can be the
   author's own PC if that one forwards a port.
2. **By a forwarded port.** Forward the organization's sync port (47734, `server
   status` prints it) on the router to the laptop. Give the station line
   `server run` prints, with the public name or address, **only to the people
   who should sync**. A dynamic-DNS name keeps the line valid when the address
   changes. What answers on that port is the sync handshake. It pins the
   server's whole key, proves the room before any data moves, and is not a
   remote shell: it opens nothing else on the laptop. Anyone who scans the
   address sees a port that refuses them. Its reach measures 0.7.

Nothing in either way writes the address into a database, a card or an
announce. On Windows the first `server run` asks the firewall to let the port
in. On a laptop, Windows' own sleep is what lowers its tier, and `server
doctor` says so (*"held back by: sleeps 2 times a day"*).

**Not yet verified end to end** on two machines across the internet (as
above, "Verified, and not").

# Not built yet

- **The reverse share and invites** (Q149): bringing a database to a station,
  and members joining, without a LAN or a tunnel.
- **Publishing over the sealed link**, so a member's Hormiga publishes to the
  station without SSH (station review §3.5).
- **An event loop** in place of the 200 ms tick (Void Hammer's, by its owner's
  ruling), and mount on demand / socket activation for idle tenants.
- **Bandwidth caps** (token buckets per link) and the disk soft/hard limits
  acting, not only reported.
- **Blind seeding** (Palabra's authored deltas, reconciliation over sealed
  addresses) and everything in the [threat model](/concepts/foundation/network-posture.md)
  that a station shared by organizations which do not trust each other's members
  needs: room key rotation (Q80) and signed deltas. (The post-quantum handshake
  with ephemeral keys, Q150, was built 2026-12-08; its outside review, Q152, is
  still owed.)
- A server build of `voidhormiga-cli` without the window library (B5).
