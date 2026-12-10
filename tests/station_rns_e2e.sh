#!/bin/bash
# The station on Reticulum (R3's exit, plans/reticulum-everywhere-2026-12-07.md):
# a station holds a database and runs its transit; a member who knows nothing of
# the station but its transit's address (as if the port were open to the
# internet) edits, and the edit must reach the station's copy. LAN presence is
# off on both sides and the member never adds the station's line, so the only
# way between them is Reticulum, through the transit.
#
#   tests/station_rns_e2e.sh <bin dir>
#
# Ports: RNS_E2E_TRANSIT (47960), 47911 and 47733 for the LAN join, 47734 for
# the tenant's own sync port (unused by the member here).
set -u
BIN="$1"
CLI="$BIN/voidhormiga-cli"; [ -x "$CLI.exe" ] && CLI="$CLI.exe"
native() { if command -v cygpath > /dev/null; then cygpath -m "$1"; else echo "$1"; fi; }
E="$(native "$(mktemp -d)")"
PORT=${RNS_E2E_TRANSIT:-47960}
PIDS=()
# A Windows program started from Git Bash is not stopped by `kill` on its
# wrapper (a test station once outlived its test by a day): stop it by its own id.
stop_all() {
  for p in "${PIDS[@]}"; do
    if [ -r "/proc/$p/winpid" ]; then taskkill //F //PID "$(cat "/proc/$p/winpid")" > /dev/null 2>&1; fi
    kill "$p" 2> /dev/null
  done
  PIDS=()
}
trap stop_all EXIT
mkdir -p "$E/A" "$E/B" "$E/PA" "$E/PB" "$E/R"
A="$E/A/org.state.json"
adm() { HORMIGA_PROFILE_DIR="$E/PA" HORMIGA_SYNC_PORT=47911 "$CLI" --state "$A" "$@"; }
sta() { HORMIGA_PROFILE_DIR="$E/PB" "$CLI" "$@"; }
say() { echo "=== $*"; }

say "the admin makes a database; the station joins it (the LAN join, as today) and adopts it"
adm --allow-effects=profile effect profile username admin-ana > /dev/null 2>&1
sta --state "$E/B/scratch.state.json" --allow-effects=profile effect profile username station > /dev/null 2>&1
for c in "mantle new antfarm" "use antfarm" "rune new hol_lan_share lan-share" "set lan-share allow yes" \
         "set lan-share key_file lan-room.key" "rune new hol_membership members" "set members store local-file" \
         "set members file members.json" "mantle new demo-org" "use demo-org" "rune new contact ana"; do
  adm $c > /dev/null 2>> "$E/a.err" || { echo "FAIL setting up: $c"; cat "$E/a.err"; exit 1; }
done
adm --allow-effects=lan-share effect lan-share 45 approve-unverified > "$E/share.out" 2> "$E/share.err" &
SHARE=$!
sleep 4
sta --state "$E/B/scratch.state.json" --allow-effects=lan-join effect lan-join 127.0.0.1 47733 "$E/B/db" \
  > "$E/join.out" 2> "$E/join.err"
wait $SHARE
MIGA=$(ls "$E"/B/db/*.miga 2> /dev/null | head -1)
[ -n "$MIGA" ] || { echo "FAIL no bundle arrived"; cat "$E/join.err"; exit 1; }
sta server tenant add org --custody host --root "$E/R" > /dev/null 2>&1
sta server adopt org "$MIGA" --root "$E/R" > /dev/null 2>&1 || { echo "FAIL the bundle would not unpack"; exit 1; }
STATE=$(ls "$E"/B/db/*.state.json | head -1)
sta server set reticulum.port "$PORT" --root "$E/R" > /dev/null || { echo "FAIL server set reticulum.port"; exit 1; }

say "the station runs its transit and its organization, with LAN presence off"
HORMIGA_STATION_ROOT="$E/R" "$CLI" server transit > "$E/transit.out" 2> "$E/transit.err" &
PIDS+=($!)
sleep 1
HORMIGA_PROFILE_DIR="$E/PB" HORMIGA_STATION_ROOT="$E/R" HORMIGA_NO_BEACON=1 "$CLI" server run \
  > "$E/station.out" 2> "$E/station.err" &
PIDS+=($!)
sleep 3

say "the admin edits, and reaches the station only through its transit"
adm rune new contact bob > /dev/null 2>&1
HORMIGA_NO_BEACON=1 HORMIGA_RNS_CONNECT="127.0.0.1:$PORT" adm --allow-effects=lan-stay effect lan-stay 40 \
  > "$E/stay.out" 2> "$E/stay.err"
sleep 4
stop_all

say "result"
grep -hE "transit:|reticulum|is near|reached|not a member|error" "$E/transit.err" "$E/station.err" "$E/stay.err" |
  sort | uniq -c | head -14
ok=1
grep -q "transit: on port $PORT, loopback only" "$E/transit.err" \
  && echo "PASS the transit listened on loopback (the port is not open)" || { echo "FAIL the transit did not start"; ok=0; }
grep -q "dialing the entry point 127.0.0.1:$PORT" "$E/station.err" \
  && echo "PASS the organization dialed its station's transit" || { echo "FAIL the organization did not dial the transit"; ok=0; }
grep -q '"bob"' "$STATE" && echo "PASS the member's edit reached the station's copy" || { echo "FAIL bob is not in the station's copy"; ok=0; }
grep -q "over the internet" "$E/stay.err" && echo "PASS over Reticulum, not the LAN" || { echo "FAIL no link over Reticulum"; ok=0; }
[ $ok = 1 ] && { echo "all passed"; rm -rf "$E"; exit 0; }
echo "some failed; the run is in $E"
exit 1
