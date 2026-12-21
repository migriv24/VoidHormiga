#!/bin/bash
# Reliability, phase 2, end to end (okf/concepts/platform/reliability.md §2):
# a member keeps a line for a station. While the station is down the member's
# own view says so; when it is back, one dial puts it right. The view stays on
# the member's device, and the station keeps its own record of itself.
#
#   tests/station_seen_e2e.sh <bin dir>
#
# Ports: 47911 and 47733 for the LAN join (as the other station tests), 47964
# for the station's sync port.
set -u
BIN="$1"
CLI="$BIN/voidhormiga-cli"; [ -x "$CLI.exe" ] && CLI="$CLI.exe"
native() { if command -v cygpath > /dev/null; then cygpath -m "$1"; else echo "$1"; fi; }
E="$(native "$(mktemp -d)")"
SPORT=${SEEN_E2E_PORT:-47964}
PIDS=()
stop_all() {
  for p in "${PIDS[@]}"; do
    if [ -r "/proc/$p/winpid" ]; then taskkill //F //PID "$(cat "/proc/$p/winpid")" > /dev/null 2>&1; fi
    kill "$p" 2> /dev/null
  done
  # and wait until each is gone: on Linux and macOS a station asked to stop
  # still answered the member's first dial while it shut down, so the "down"
  # view counted one success (CI, 2026-12-20; Windows's taskkill /F is at once)
  for p in "${PIDS[@]}"; do
    for _ in $(seq 1 40); do kill -0 "$p" 2> /dev/null || break; sleep 0.25; done
    kill -9 "$p" 2> /dev/null
    wait "$p" 2> /dev/null
  done
  PIDS=()
}
trap stop_all EXIT
mkdir -p "$E/A" "$E/B" "$E/PA" "$E/PB" "$E/R"
A="$E/A/org.state.json"
adm() { HORMIGA_PROFILE_DIR="$E/PA" HORMIGA_SYNC_PORT=47911 HORMIGA_NO_BEACON=1 "$CLI" --state "$A" "$@"; }
sta() { HORMIGA_PROFILE_DIR="$E/PB" "$CLI" "$@"; }
say() { echo "=== $*"; }
wait_for() {  # <file> <pattern> <seconds>
  for _ in $(seq 1 $(($3 * 4))); do grep -q "$2" "$1" 2> /dev/null && return 0; sleep 0.25; done
  return 1
}
start_station() {
  HORMIGA_PROFILE_DIR="$E/PB" HORMIGA_STATION_ROOT="$E/R" HORMIGA_NO_BEACON=1 "$CLI" server run \
    > "$E/station$1.out" 2> "$E/station$1.err" &
  PIDS+=($!)
  wait_for "$E/station$1.err" "lan-station add" 20 || { echo "FAIL the station did not start"; cat "$E/station$1.err"; exit 1; }
}

say "the admin makes a database; the station joins it and adopts it"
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
# the admin deletes a rune after the copy left and before the station first syncs:
# it must stay deleted, which needs the station to start from the admin's history
adm rm ana > /dev/null 2>&1 || { echo "FAIL the admin could not delete ana"; exit 1; }
sta server tenant add org --custody host --port "$SPORT" --root "$E/R" > /dev/null 2>&1
sta server adopt org "$MIGA" --root "$E/R" > /dev/null 2>&1 || { echo "FAIL the bundle would not unpack"; exit 1; }

say "the station starts once, so the admin can copy its line; then it stops"
start_station 1
LINE=$(grep -o "lan-station add [^ ]* [0-9a-f]\{64\} pq=[0-9a-f]*" "$E/station1.err" | head -1)
KEY=$(echo "$LINE" | awk '{print $4}')
PQ=$(echo "$LINE" | awk '{print $5}')
[ -n "$KEY" ] || { echo "FAIL no station line printed"; cat "$E/station1.err"; exit 1; }
stop_all
adm --allow-effects=lan-station effect lan-station add "127.0.0.1:$SPORT" "$KEY" "$PQ" ourstation > /dev/null 2>&1 \
  || { echo "FAIL lan-station add"; exit 1; }

say "the station is down: the member tries it on its backoff"
adm --allow-effects=lan-stay effect lan-stay 12 > "$E/stay1.out" 2> "$E/stay1.err"
HORMIGA_PROFILE_DIR="$E/PA" "$CLI" reliability seen --json > "$E/seen1.json"
adm --allow-effects=lan-station effect lan-station list > /dev/null 2> "$E/list1.err"

say "the station is back: one dial puts it right"
start_station 2
adm rune new contact bob > /dev/null 2>&1
adm --allow-effects=lan-stay effect lan-stay 10 > "$E/stay2.out" 2> "$E/stay2.err"
HORMIGA_PROFILE_DIR="$E/PA" "$CLI" reliability seen --json > "$E/seen2.json"
adm --allow-effects=lan-station effect lan-station list > /dev/null 2> "$E/list2.err"
sleep 3  # the station writes its copy two seconds after a merge settles
stop_all
HORMIGA_PROFILE_DIR="$E/PB" "$CLI" reliability --json > "$E/station_self.json"

say "result"
cat "$E/list1.err" "$E/list2.err"
ok=1
py() { python -c "import json,sys; d=json.load(open(sys.argv[1])); $2" "$1" 2> /dev/null; }
py "$E/seen1.json" "s=[x for x in d if x['kind']=='station']; sys.exit(0 if s and s[0]['down'] and s[0]['ok']==0 and s[0]['tried']>=2 and s[0]['hours_down']<0.1 else 1)" \
  && echo "PASS while it was down, the member's view said down" || { echo "FAIL the view did not say down"; cat "$E/seen1.json"; ok=0; }
grep -q "not reached for" "$E/list1.err" \
  && echo "PASS lan-station list said it was not reached" || { echo "FAIL lan-station list said nothing"; ok=0; }
py "$E/seen2.json" "s=[x for x in d if x['kind']=='station']; sys.exit(0 if s and not s[0]['down'] and s[0]['ok']>=1 else 1)" \
  && echo "PASS once it answered, it was up again" || { echo "FAIL still down after it answered"; cat "$E/seen2.json" "$E/stay2.err"; ok=0; }
grep -q "publishes: " "$E/list2.err" && grep -qE "no dependable holder|holds this database" "$E/list2.err" \
  && echo "PASS lan-station list said what the station publishes, and who holds the database" \
  || { echo "FAIL lan-station list said nothing of what the station publishes"; ok=0; }
grep -q "reached .* ago" "$E/list2.err" \
  && echo "PASS lan-station list said when it was reached" || { echo "FAIL lan-station list did not say reached"; ok=0; }
STATE=$(ls "$E"/B/db/*.state.json | head -1)
grep -q '"bob"' "$STATE" && echo "PASS the member's edit reached the station" || { echo "FAIL bob is not in the station's copy"; ok=0; }
py "$STATE" "sys.exit(0 if not [r for m in d['mantles'] for r in m['runes'] if r['spirit']['name']=='ana'] else 1)" \
  && echo "PASS a rune the admin deleted after the copy stayed deleted" || { echo "FAIL ana came back in the station's copy"; ok=0; }
grep -q "the shared history starts from the host's (network replica)" "$E"/station*.err && [ ! -e "$E/B/db/sync-start.replica.json" ] \
  && echo "PASS the station started from the admin's history" || { echo "FAIL the station never read the starting history"; ok=0; }
# a merge may count a conflict between two batches of one exchange (a
# deletion whose record arrived before the rest); what must not happen is a
# phantom change, or a conflict still standing for someone to answer
grep -qE "round-trip|sync: conflict: " "$E"/station*.err "$E"/stay*.err \
  && { echo "FAIL a conflict is standing, or a merge did not round-trip"; grep -hE "round-trip|sync: conflict: " "$E"/station*.err "$E"/stay*.err; ok=0; } \
  || echo "PASS no conflict left standing and no phantom change in any merge"
# its two runs were seconds apart: under the 150 s that counts as off, so one run, rightly
py "$E/station_self.json" "sys.exit(0 if d['since']>0 and d['evidence']['starts']>=1 else 1)" \
  && echo "PASS the station kept its own record, in its own profile" || { echo "FAIL no station record"; cat "$E/station_self.json"; ok=0; }
[ ! -e "$E/PB/reliability_seen.json" ] \
  && echo "PASS the station tried no one, so it holds no view of others" || { echo "FAIL the station holds a view"; ok=0; }
# phase 3: a station publishes itself into the copy it holds: its tier, six rounded
# numbers as edges, a date; no hours unless asked (reliability publish hours on)
py "$STATE" "
import re
net=[m for m in d['mantles'] if m['name']=='network']
me=[r for m in net for r in m['runes'] if r['spirit']['name'].startswith('p-') and r['content'].get('serves')=='station']
assert len(me)==1, 'no station profile'
c=me[0]['content']
assert c['tier'] in ('unknown','occasional','scheduled','dependable','always'), c
assert re.fullmatch(r'\d{4}-\d{2}-\d{2}', c['measured']), c
assert c.get('schedule','')=='', 'hours published without being asked'
name=me[0]['spirit']['name']
rel=[e for m in net for e in m.get('layout',{}).get('edges',[]) if e.get('from')==name and e.get('relation')=='reliability']
assert len(rel)==6, rel
for x in rel:
    w=x['weight']
    assert 0<=w<=1 and abs(w*100-round(w*100))<1e-6, x
" && echo "PASS the station published its tier and six rounded numbers, no hours" \
  || { echo "FAIL the station's published reliability"; py "$STATE" "print(json.dumps([r for m in d['mantles'] if m['name']=='network' for r in m['runes']])[:1500])"; ok=0; }
grep -qE '"(slots|links_ok|run_decayed|inbound_internet|streak_since)"' "$STATE" \
  && { echo "FAIL the device's record reached the database"; ok=0; } || echo "PASS nothing of the record itself is in the database"
[ $ok = 1 ] && { echo "all passed"; rm -rf "$E"; exit 0; }
echo "some failed; the run is in $E"
exit 1
