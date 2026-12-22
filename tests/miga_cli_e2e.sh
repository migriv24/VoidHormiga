#!/usr/bin/env bash
# miga_cli_e2e.sh — an agent on a .miga, and `plaza search` across databases
# (2026-12-21; main/miga_cli.hpp, app/plaza_search.hpp).
#
# Until 0.8.0 every verb refused a .miga, the form every database on a device
# is in, so an agent could list a person's databases and touch none of them.
# This drives what changed, as an agent would:
#   - `--state X.miga` reads it, and a run that writes nothing leaves the file
#     exactly as it was (no backup, same bytes);
#   - an edit is saved back into the .miga, with a backup first, and is there
#     when it is opened afresh;
#   - a .miga that does not exist is refused, never created as plain JSON;
#   - a person holding it open in an app: an edit is refused before it runs,
#     a --no-save read is allowed;
#   - `plaza search` finds a card by part of its name and by tag, in every
#     database here, and leaves each .miga untouched;
#   - `miga info|list|show|forget` read a large one a piece at a time, and
#     withhold what is personal, internal or secret; `guide` answers;
#   - an Antfarm edit on a .miga is saved back into it.
# Everything per user is in a sandbox (HORMIGA_DATA_DIR, RANCHO_*_DIR).
#
#   miga_cli_e2e.sh <bin dir>
set -u
BIN="$1"
CLI="$BIN/voidhormiga-cli"; [ -x "$CLI.exe" ] && CLI="$CLI.exe"
native() { if command -v cygpath > /dev/null; then cygpath -m "$1"; else echo "$1"; fi; }
E="$(native "$(mktemp -d)")"
export HORMIGA_DATA_DIR="$E/data" RANCHO_CACHE_DIR="$E/cache" RANCHO_KEEP_DIR="$E/keep"
unset HORMIGA_PROFILE_DIR
DB="$E/data/HormigaFiles"   # the sandbox's databases folder: what `plaza databases` lists
mkdir -p "$DB" "$E/src"
ok=1
pass() { echo "PASS $1"; }
fail() { echo "FAIL $1"; ok=0; }
sum() { cksum < "$1" | cut -d' ' -f1-2; }

# a database, made as a state document and packed, as a person's would be
S="$E/src/org.state.json"
for c in "mantle new demo-org" "use demo-org" "rune new contact ana_ruiz" "set ana_ruiz display_name Ana" \
         "tag ana_ruiz +volunteer" "rune new contact bo_lee" "rune new event harvest_fair" "tag harvest_fair +volunteer"; do
  # shellcheck disable=SC2086
  "$CLI" --state "$S" $c > /dev/null 2>&1
done
"$CLI" --state "$S" --allow-effects=pack-database effect pack-database "$DB/org.miga" > /dev/null 2>&1
[ -f "$DB/org.miga" ] || { echo "FAIL could not make the test database"; exit 1; }

before=$(sum "$DB/org.miga")
"$CLI" --state "$DB/org.miga" ls > "$E/ls.txt" 2> "$E/ls.err"
grep -q ana_ruiz "$E/ls.txt" && grep -q harvest_fair "$E/ls.txt" && pass "a .miga reads" || { fail "a .miga does not read"; cat "$E/ls.err"; }
[ "$(sum "$DB/org.miga")" = "$before" ] && [ ! -d "$E/keep/hormiga/backups" ] \
  && pass "a run that writes nothing leaves the .miga as it was" || fail "reading changed the .miga or backed it up"

# a .miga packed elsewhere (the app, a phone, an older Hormiga): its document lacks
# what a session adds to every document it writes. A read must still not repack it.
PYTHON=$(command -v python3 || command -v python)
"$PYTHON" - "$S" "$DB/raw.miga" << 'PY'
import json, sys
st = json.load(open(sys.argv[1], encoding="utf-8"))
for k in ("scripts", "_baseline"): st.pop(k, None)
st.get("config", {}).pop("actor", None)
json.dump({"magic": "MIGA", "version": 3, "meta": {"name": "raw"}, "state": st, "assets": {}},
          open(sys.argv[2], "w", encoding="utf-8"))
PY
before=$(sum "$DB/raw.miga")
"$CLI" --state "$DB/raw.miga" ls > /dev/null 2>&1
[ "$(sum "$DB/raw.miga")" = "$before" ] && [ ! -d "$E/keep/hormiga/backups" ] \
  && pass "a read of a .miga packed elsewhere does not repack it" || fail "a read repacked a .miga packed elsewhere"
rm -f "$DB/raw.miga"

"$CLI" --state "$DB/org.miga" rune new contact cy_park > /dev/null 2> "$E/edit.err"
[ "$(ls "$E/keep/hormiga/backups" 2> /dev/null | grep -c '^org-.*\.miga$')" = 1 ] && pass "the .miga was backed up before the save" \
  || { fail "no backup before the save"; cat "$E/edit.err"; }
rm -rf "$E/cache/hormiga-cli"
"$CLI" --state "$DB/org.miga" ls 2> /dev/null | grep -q cy_park && pass "the edit is in the .miga, opened afresh" \
  || fail "the edit did not reach the .miga"

"$CLI" --state "$DB/nope.miga" ls > /dev/null 2>&1 && fail "a missing .miga was not refused" || true
[ ! -e "$DB/nope.miga" ] && pass "a missing .miga is refused and not created" || fail "a missing .miga was created"

# a person has it open: an app's working copy of it holds their claim (no pid: one we cannot ask about is alive)
W="$E/cache/hormiga/wc-test"
mkdir -p "$W"
printf '{"authority":"%s","rancho_cache":1,"ahead":false,"database":"","seen":{"exists":false,"size":0,"mtime":0}}' \
  "$DB/org.miga" > "$W/cache.json"
printf '{"actor":"human:hormiga","kind":"human","token":"t","opened":"2026-12-21T00:00:00Z"}' > "$W/org.state.json.lock"
before=$(sum "$DB/org.miga")
"$CLI" --state "$DB/org.miga" rune new contact dee > /dev/null 2> "$E/held.err" && fail "an edit ran while a person had it open" \
  || { grep -q "open in" "$E/held.err" && pass "an edit is refused while a person has it open" || { fail "refused, but not for that"; cat "$E/held.err"; }; }
"$CLI" --state "$DB/org.miga" --no-save ls 2> /dev/null | grep -q cy_park && pass "--no-save reads it while a person has it open" \
  || fail "--no-save could not read it"
[ "$(sum "$DB/org.miga")" = "$before" ] && pass "and it was left as it was" || fail "it changed while a person had it open"
rm -rf "$W"

# plaza search: every database here, by part of a name and by tag
before=$(sum "$DB/org.miga")
"$CLI" plaza search ruiz --json > "$E/s1.json" 2> /dev/null
"$CLI" plaza search volunteer --tag --json > "$E/s2.json" 2> /dev/null
"$PYTHON" - "$E/s1.json" "$E/s2.json" << 'PY'
import json, sys
a = json.load(open(sys.argv[1])); b = json.load(open(sys.argv[2]))
names = lambda d: sorted(h["name"] for h in d["hits"])
assert names(a) == ["ana_ruiz"], names(a)
assert a["hits"][0]["kind"] == "contact" and a["hits"][0]["label"] == "Ana", a["hits"][0]
assert names(b) == ["ana_ruiz", "harvest_fair"], names(b)
PY
[ $? = 0 ] && pass "plaza search finds a card by name and by tag" || { fail "plaza search"; cat "$E/s1.json" "$E/s2.json"; }
[ "$(sum "$DB/org.miga")" = "$before" ] && pass "searching leaves the .miga as it was" || fail "searching changed the .miga"

# reading a large one a piece at a time (main/miga_read.hpp, 2026-12-22): what it
# holds, one page of cards, one card with what is personal, internal or secret withheld
"$CLI" --state "$DB/org.miga" set ana_ruiz email ana@example.org > /dev/null 2>&1
"$CLI" --state "$DB/org.miga" set ana_ruiz notes kept-private > /dev/null 2>&1
"$CLI" --state "$DB/org.miga" set ana_ruiz api_token s3cr3t > /dev/null 2>&1
before=$(sum "$DB/org.miga")
"$CLI" miga info org --json > "$E/info.json" 2> /dev/null
"$CLI" miga list org --kind contact --limit 2 --json > "$E/p1.json" 2> /dev/null
"$CLI" miga list org --kind contact --limit 2 --offset 2 --json > "$E/p2.json" 2> /dev/null
"$CLI" miga list org --tag volunteer --count --json > "$E/n.json" 2> /dev/null
"$CLI" miga show org ana_ruiz --json > "$E/c1.json" 2> /dev/null
"$CLI" miga show org ana_ruiz --reveal personal --json > "$E/c2.json" 2> /dev/null
"$CLI" miga show org ana_ruiz --reveal all --json > "$E/c3.json" 2> /dev/null
"$PYTHON" - "$E" << 'PY'
import json, sys, os
d = lambda n: json.load(open(os.path.join(sys.argv[1], n), encoding="utf-8"))
info = d("info.json")
sec = {s["mantle"]: s for s in info["sections"]}
assert sec["demo-org"]["cards"] == 4 and sec["demo-org"]["kinds"] == {"contact": 3, "event": 1}, sec
assert info["format"].startswith("v3") and info["open_by_a_person"] == "", info
p1, p2 = d("p1.json"), d("p2.json")
assert p1["mantle"] == "demo-org" and len(p1["cards"]) == 2 and p1["next_offset"] == 2, p1
assert len(p2["cards"]) == 1 and "next_offset" not in p2, p2
assert {c["name"] for c in p1["cards"] + p2["cards"]} == {"ana_ruiz", "bo_lee", "cy_park"}
assert d("n.json")["count"] == 2
c1, c2, c3 = d("c1.json")["fields"], d("c2.json")["fields"], d("c3.json")["fields"]
assert c1["display_name"] == "Ana", c1
assert c1["email"].startswith("[personal") and c1["notes"].startswith("[internal"), c1
assert c2["email"] == "ana@example.org" and c2["notes"].startswith("[internal"), c2
assert c3["notes"] == "kept-private", c3
for c in (c1, c2, c3): assert "s3cr3t" not in json.dumps(c) and "never shown" in c["api_token"], c
PY
[ $? = 0 ] && pass "miga info, list (by page, kind, tag) and show (withheld unless revealed; a secret never)" \
  || { fail "the readers"; cat "$E/info.json" "$E/p1.json" "$E/c1.json"; }
"$CLI" miga show org ana_ruiz 2> /dev/null | grep -q "s3cr3t" && fail "a secret was printed" || pass "a secret is never printed"
"$CLI" miga list org --mantle nope > /dev/null 2>&1 && fail "an unknown section was not refused" || pass "an unknown section is refused"
[ "$(sum "$DB/org.miga")" = "$before" ] && pass "reading leaves the .miga as it was" || fail "reading changed the .miga"
"$CLI" miga forget org 2> /dev/null | grep -q "removed 1" && pass "miga forget removes its index" || fail "miga forget"
[ "$(sum "$DB/org.miga")" = "$before" ] && pass "and not the .miga" || fail "forget changed the .miga"

# the map, for an agent that knows nothing yet
gok=1
for t in "" databases privacy website antfarm plaza changes; do
  # shellcheck disable=SC2086
  [ -n "$("$CLI" guide $t 2> /dev/null)" ] || { gok=0; echo "  guide $t printed nothing"; }
done
"$CLI" guide nope > /dev/null 2>&1 && gok=0
"$CLI" miga help 2> /dev/null | grep -q "miga show" || gok=0
[ $gok = 1 ] && pass "guide and its topics, miga help" || fail "guide"

# an Antfarm edit on a .miga is saved back into it (it returned before the save until 2026-12-22)
"$CLI" --state "$DB/org.miga" farm init > /dev/null 2> "$E/farm.err"
rm -rf "$E/cache/hormiga-cli"
"$CLI" miga forget --all > /dev/null 2>&1
"$CLI" miga info org --json 2> /dev/null | grep -q '"mantle": "farm"' && pass "an Antfarm edit is saved into the .miga" \
  || { fail "the Antfarm edit did not reach the .miga"; cat "$E/farm.err"; }

[ $ok = 1 ] && { echo "all passed"; rm -rf "$E"; exit 0; }
echo "kept: $E"
exit 1
