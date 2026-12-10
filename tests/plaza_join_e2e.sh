#!/bin/bash
# A join decided by Plaza's book (2026-12-09): the sharer has given the joiner a
# tag that opens the database with VIEW only. The join must say so on both
# sides, and the joiner's device, once it holds view, must refuse to host the
# database for anyone else ("hormiga will just not permit the user to SEND the
# database"). A second joiner the book says nothing about gets share, as every
# join approved by its code always has.
#
#   tests/plaza_join_e2e.sh <bin dir>
#
# Ports: 47912/47922/47932 (sync) and 47733 (the join), one join at a time.
set -u
BIN="$1"
CLI="$BIN/voidhormiga-cli"; [ -x "$CLI.exe" ] && CLI="$CLI.exe"
native() { if command -v cygpath > /dev/null; then cygpath -m "$1"; else echo "$1"; fi; }
E="$(native "$(mktemp -d)")"
mkdir -p "$E/A" "$E/B" "$E/C" "$E/PA" "$E/PB" "$E/PC"
A="$E/A/org.state.json"
adm() { HORMIGA_PROFILE_DIR="$E/PA" HORMIGA_SYNC_PORT=47912 "$CLI" --state "$A" "$@"; }
apz() { HORMIGA_PROFILE_DIR="$E/PA" "$CLI" plaza "$@"; }  # the sharer's book: a verb of the process
vol() { HORMIGA_PROFILE_DIR="$E/PB" HORMIGA_SYNC_PORT=47922 "$CLI" "$@"; }
oth() { HORMIGA_PROFILE_DIR="$E/PC" HORMIGA_SYNC_PORT=47932 "$CLI" "$@"; }
say() { echo "=== $*"; }
ok=1

say "the sharer makes a database; a volunteer and a friend have profiles"
adm --allow-effects=profile effect profile username admin-ana > /dev/null 2>&1
vol --state "$E/B/scratch.state.json" --allow-effects=profile effect profile username vol-bo > /dev/null 2>&1
oth --state "$E/C/scratch.state.json" --allow-effects=profile effect profile username friend-cy > /dev/null 2>&1
for c in "mantle new antfarm" "use antfarm" "rune new hol_lan_share lan-share" "set lan-share allow yes" \
         "set lan-share key_file lan-room.key" "rune new hol_membership members" "set members store local-file" \
         "set members file members.json" "mantle new demo-org" "use demo-org" "rune new contact ana"; do
  adm $c > /dev/null 2>> "$E/a.err" || { echo "FAIL setting up: $c"; cat "$E/a.err"; exit 1; }
done

say "the sharer gives the volunteer a tag that opens this database with view"
PIN=$(vol plaza me --json | sed -n 's/.*"pin": "\([0-9a-f]*\)".*/\1/p')
[ ${#PIN} = 32 ] || { echo "FAIL no pin for the volunteer"; exit 1; }
apz tag new volunteer > /dev/null 2>&1 || { echo "FAIL tag new"; exit 1; }
apz grant volunteer org-state.miga --right view  # a state file is sent as <stem>.miga > /dev/null 2>&1 || { echo "FAIL grant"; exit 1; }
apz give volunteer "$PIN" --name bo > /dev/null 2>&1 || { echo "FAIL give"; exit 1; }

join() {  # join <who-fn> <state dir> -> the share's and the join's stderr in $E/<dir>
  local who=$1 dir=$2
  HORMIGA_SYNC_TRACE=1 adm --allow-effects=lan-share effect lan-share 45 approve-unverified > /dev/null 2> "$E/$dir/share.err" &
  local share=$!
  sleep 4
  $who --state "$E/$dir/scratch.state.json" --allow-effects=lan-join effect lan-join 127.0.0.1 47733 "$E/$dir/db" \
    > /dev/null 2> "$E/$dir/join.err"
  wait $share
}

say "the volunteer joins"
join vol B
ls "$E"/B/db/*.miga > /dev/null 2>&1 || { echo "FAIL no bundle arrived"; cat "$E/B/join.err"; exit 1; }
grep -q "vol-bo joins with view" "$E/B/share.err" \
  && echo "PASS the sharer gave view, from its book" || { echo "FAIL the sharer did not give view"; cat "$E/B/share.err"; ok=0; }
grep -q "it arrived with view" "$E/B/join.err" \
  && echo "PASS the volunteer was told view" || { echo "FAIL the volunteer was not told view"; cat "$E/B/join.err"; ok=0; }

say "the friend, whom the book does not name, joins"
join oth C
grep -q "joins with" "$E/C/share.err" \
  && { echo "FAIL the friend was given less than share"; ok=0; } || echo "PASS the friend joined with share (approved by code)"
grep -q "it arrived with" "$E/C/join.err" && { echo "FAIL the friend was told a limited right"; ok=0; }

say "holding view, the volunteer's device refuses to host the database"
MIGA=$(ls "$E"/B/db/*.miga | head -1)
vol server tenant add bo --custody host --root "$E/R" > /dev/null 2>&1
vol server adopt bo "$MIGA" --root "$E/R" > /dev/null 2>&1 || { echo "FAIL the bundle would not unpack"; exit 1; }
B=$(ls "$E"/B/db/*.state.json | head -1)
ID=$(grep -o '"db-[0-9a-f]*"' "$B" | head -1 | tr -d '"')
[ -n "$ID" ] || { echo "FAIL no sync id in the volunteer's copy"; exit 1; }
mkdir -p "$E/PB/databases/$ID"
echo view > "$E/PB/databases/$ID/right"   # what the app records when it opens the joined database
HORMIGA_PROFILE_DIR="$E/PB" HORMIGA_SYNC_PORT=47922 "$CLI" --state "$B" --allow-effects=lan-share \
  effect lan-share 5 > /dev/null 2> "$E/B/reshare.err"
grep -q "with view, which does not include passing it on" "$E/B/reshare.err" \
  && echo "PASS hosting it again was refused" || { echo "FAIL the volunteer could host it"; cat "$E/B/reshare.err"; ok=0; }

[ $ok = 1 ] && { echo "plaza join e2e: all passed"; rm -rf "$E"; exit 0; }
echo "plaza join e2e: FAILED (kept $E)"
exit 1
