#!/bin/bash
# Two members of one database sync ONLY through a Reticulum entry point: the exit
# test of R2 (plans/reticulum-everywhere-2026-12-07.md). LAN presence is off; each
# member dials out to the entry point (a hormiga_rns_tcp_peer in its "entry" role,
# standing in for a station or a public node), and each must get the other's edit.
# If Python has the reference Reticulum (`pip install rns`), an observer on the
# same entry point records every announce, and none may carry a name or a
# fingerprint: what a stranger on the network sees is a room tag that rotates.
#
#   tests/rns_members_e2e.sh <bin dir> [python]
#
# Ports: RNS_E2E_PORT (entry point, 47950), and 47911/47921/47733 for the LAN join.
set -u
BIN="$1"
PY="${2:-python3}"
CLI="$BIN/voidhormiga-cli"; [ -x "$CLI.exe" ] && CLI="$CLI.exe"
PEER="$BIN/hormiga_rns_tcp_peer"; [ -x "$PEER.exe" ] && PEER="$PEER.exe"
HERE="$(cd "$(dirname "$0")" && pwd)"
native() { if command -v cygpath > /dev/null; then cygpath -m "$1"; else echo "$1"; fi; }
E="$(native "$(mktemp -d)")"
PORT=${RNS_E2E_PORT:-47950}
PIDS=()
stop_all() { for p in "${PIDS[@]}"; do kill "$p" 2>/dev/null; done; }
trap stop_all EXIT
mkdir -p "$E/A" "$E/B" "$E/PA" "$E/PB"
A="$E/A/org.state.json"
adm() { HORMIGA_PROFILE_DIR="$E/PA" HORMIGA_SYNC_PORT=47911 "$CLI" --state "$A" "$@"; }
mem() { HORMIGA_PROFILE_DIR="$E/PB" HORMIGA_SYNC_PORT=47921 "$CLI" "$@"; }
say() { echo "=== $*"; }

say "the admin makes a database; a member joins it (the LAN join, as today)"
adm --allow-effects=profile effect profile username admin-ana > /dev/null 2>&1
mem --state "$E/B/scratch.state.json" --allow-effects=profile effect profile username member-bo > /dev/null 2>&1
for c in "mantle new antfarm" "use antfarm" "rune new hol_lan_share lan-share" "set lan-share allow yes" \
         "set lan-share key_file lan-room.key" "rune new hol_membership members" "set members store local-file" \
         "set members file members.json" "mantle new demo-org" "use demo-org" "rune new contact ana"; do
  adm $c > /dev/null 2>> "$E/a.err" || { echo "FAIL setting up: $c"; cat "$E/a.err"; exit 1; }
done
adm --allow-effects=lan-share effect lan-share 45 approve-unverified > "$E/share.out" 2> "$E/share.err" &
SHARE=$!
sleep 4
mem --state "$E/B/scratch.state.json" --allow-effects=lan-join effect lan-join 127.0.0.1 47733 "$E/B/db" \
  > "$E/join.out" 2> "$E/join.err"
wait $SHARE
MIGA=$(ls "$E"/B/db/*.miga 2> /dev/null | head -1)
[ -n "$MIGA" ] || { echo "FAIL no bundle arrived"; cat "$E/join.err"; exit 1; }
mem server tenant add bo --custody host --root "$E/R" > /dev/null 2>&1
mem server adopt bo "$MIGA" --root "$E/R" > /dev/null 2>&1 || { echo "FAIL the bundle would not unpack"; exit 1; }
B=$(ls "$E"/B/db/*.state.json | head -1)
[ -n "$B" ] || { echo "FAIL the member has no state file"; exit 1; }

say "an entry point, an observer if Python has Reticulum, and both members on Reticulum only"
"$PEER" entry --dir "$E/entry" --listen "$PORT" --seconds 120 > "$E/entry.out" 2>&1 &
PIDS+=($!)
sleep 1
OBSERVE=0
if "$PY" -c "import RNS" 2> /dev/null; then
  OBSERVE=1
  "$PY" "$HERE/rns_observer.py" "$E/obs" "$PORT" 90 > "$E/obs.out" 2>&1 &
  PIDS+=($!)
else
  echo "SKIP the observer: $PY has no Reticulum (pip install rns)"
fi
adm rune new contact bob > /dev/null 2>&1
mem --state "$B" rune new contact carol > /dev/null 2>&1
export HORMIGA_NO_BEACON=1 HORMIGA_RNS_CONNECT="127.0.0.1:$PORT"
adm --allow-effects=lan-stay effect lan-stay 50 > "$E/a-stay.out" 2> "$E/a-stay.err" &
A_STAY=$!
mem --state "$B" --allow-effects=lan-stay effect lan-stay 50 > "$E/b-stay.out" 2> "$E/b-stay.err"
wait $A_STAY
unset HORMIGA_NO_BEACON HORMIGA_RNS_CONNECT

say "result"
grep -hE "reticulum|is near|reached|not a member|room key|error" "$E/a-stay.err" "$E/b-stay.err" | sort | uniq -c | head -12
ok=1
grep -q '"bob"' "$B" && echo "PASS the member has the admin's edit" || { echo "FAIL bob is not in the member's file"; ok=0; }
grep -q '"carol"' "$A" && echo "PASS the admin has the member's edit" || { echo "FAIL carol is not in the admin's file"; ok=0; }
grep -q "over the internet" "$E/a-stay.err" "$E/b-stay.err" \
  && echo "PASS the link says it is over the internet" || { echo "FAIL no link over the internet"; ok=0; }
if [ $OBSERVE = 1 ]; then
  stop_all; sleep 1
  N=$(grep -c "^ANNOUNCE" "$E/obs.out")
  echo "the observer heard $N announce(s)"
  if [ "$N" -gt 0 ] && ! grep "^ANNOUNCE" "$E/obs.out" | grep -qiE 'admin-ana|member-bo|"fp"|"user"|"room"'; then
    echo "PASS no announce names anyone"
  else
    echo "FAIL an announce named someone, or none was heard:"; head -5 "$E/obs.out"; ok=0
  fi
fi
[ $ok = 1 ] && { echo "all passed"; rm -rf "$E"; exit 0; }
echo "some failed; the run is in $E"
exit 1
