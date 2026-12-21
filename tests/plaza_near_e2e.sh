#!/usr/bin/env bash
# plaza_near_e2e.sh — the open plaza, three devices on one computer
# (2026-12-20; okf/concepts/sections/plaza.md §3).
#
# Three CLIs, each its own profile, each beaconing over the desktop stand-in
# (HORMIGA_SIM_BEACON: datagrams on 127.0.0.1) at a strength of its own: Ana
# reads strong to everyone (near), Bo medium, Cy weak (far). Each runs
# `effect plaza-near` at the same time and prints its square as JSON. The
# checks are what a person would notice: everyone sees the other two by name,
# the right kind of device, the nearer one nearer; and nothing in what crossed
# names a pin.
#
#   plaza_near_e2e.sh <bin dir>
set -u
BIN="$1"
CLI="$BIN/voidhormiga-cli"; [ -x "$CLI.exe" ] && CLI="$CLI.exe"
native() { if command -v cygpath > /dev/null; then cygpath -m "$1"; else echo "$1"; fi; }
E="$(native "$(mktemp -d)")"
BASE=${PLAZA_E2E_PORT:-47870}
PA=$BASE; PB=$((BASE + 1)); PC=$((BASE + 2))

dev() {  # dev <name> <dir> <listen> <to> <rssi> <args...>
  local name=$1 dir=$2 listen=$3 to=$4 rssi=$5
  shift 5
  HORMIGA_PROFILE_DIR="$E/$dir" HORMIGA_NO_BEACON=1 HORMIGA_SYNC_PORT=$((listen + 100)) \
    HORMIGA_SIM_BEACON="listen:$listen;to:$to;rssi:$rssi" "$CLI" --state "$E/$dir.state.json" "$@"
}
for d in A B C; do mkdir -p "$E/$d"; done
dev ana A $PA "$PB,$PC" -50 --allow-effects=profile effect profile username Ana > /dev/null 2>&1
dev bo B $PB "$PA,$PC" -62 --allow-effects=profile effect profile username Bo > /dev/null 2>&1
dev cy C $PC "$PA,$PB" -82 --allow-effects=profile effect profile username Cy > /dev/null 2>&1
HORMIGA_PROFILE_DIR="$E/B" "$CLI" plaza device laptop > /dev/null 2>&1
HORMIGA_PROFILE_DIR="$E/C" "$CLI" plaza look set shirt=3 pattern=stripes > /dev/null 2>&1

echo "=== three devices on the plaza for 12 seconds"
dev ana A $PA "$PB,$PC" -50 --json --allow-effects=plaza-near effect plaza-near 12 json > "$E/a.json" 2> "$E/a.err" &
dev bo B $PB "$PA,$PC" -62 --json --allow-effects=plaza-near effect plaza-near 12 json > "$E/b.json" 2> "$E/b.err" &
dev cy C $PC "$PA,$PB" -82 --json --allow-effects=plaza-near effect plaza-near 12 json > "$E/c.json" 2> "$E/c.err" &
wait

ok=1
py() { python -c "import json,sys
lines=[l for l in open(sys.argv[1]).read().splitlines() if l.strip()]
d=json.loads(lines[-1])
if isinstance(d,dict) and 'data' in d: d=d['data']
if isinstance(d,str): d=json.loads(d)
$2" "$1"; }
for who in a b c; do
  py "$E/$who.json" "
names=sorted(p['name'] for p in d['people'] if not p['me'])
sys.exit(0 if len(names)==2 and all(n for n in names) else 1)" \
    && echo "PASS $who sees the other two by name" || { echo "FAIL $who does not see both"; cat "$E/$who.json" "$E/$who.err"; ok=0; }
done
py "$E/a.json" "
p={x['name']:x for x in d['people']}
sys.exit(0 if p['Bo']['kind']=='laptop' and p['Cy']['kind']=='desktop' else 1)" \
  && echo "PASS each device says what it is" || { echo "FAIL the kinds"; ok=0; }
py "$E/a.json" "
p={x['name']:x for x in d['people']}
sys.exit(0 if p['Bo']['meters'] < p['Cy']['meters'] else 1)" \
  && echo "PASS Ana sees Bo nearer than Cy" || { echo "FAIL the order from Ana"; cat "$E/a.json"; ok=0; }
py "$E/c.json" "
p={x['name']:x for x in d['people']}
sys.exit(0 if p['Ana']['meters'] < p['Bo']['meters'] else 1)" \
  && echo "PASS Cy sees Ana nearer than Bo" || { echo "FAIL the order from Cy"; cat "$E/c.json"; ok=0; }
py "$E/a.json" "
p={x['name']:x for x in d['people']}
sys.exit(0 if p['Cy']['look'][4:8]=='0301' else 1)" \
  && echo "PASS a chosen look crosses (Cy's green stripes)" || { echo "FAIL the look"; ok=0; }
py "$E/b.json" "
ids={x['sid'] for x in d['people']}
others=[x['sid'] for x in d['people'] if not x['me']]
sys.exit(0 if any(pr['a'] in others and pr['b'] in others for pr in d['pairs']) else 1)" \
  && echo "PASS Bo knows how far apart the other two are" || { echo "FAIL no distance between the others"; cat "$E/b.json"; ok=0; }
# nothing that crossed names a pin: the pins are each profile's own, and none is in anyone's square
for d in A B C; do
  PIN=$(HORMIGA_PROFILE_DIR="$E/$d" "$CLI" plaza pin --hex 2> /dev/null)
  [ -n "$PIN" ] || { echo "FAIL no pin for $d"; ok=0; continue; }
  if grep -q "$PIN" "$E"/a.json "$E"/b.json "$E"/c.json; then echo "FAIL a pin crossed the plaza"; ok=0; fi
done
[ $ok = 1 ] && echo "PASS no pin crossed the plaza"
[ $ok = 1 ] && { echo "all passed"; rm -rf "$E"; exit 0; }
echo "kept: $E"
exit 1
