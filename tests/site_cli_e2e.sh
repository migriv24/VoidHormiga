#!/usr/bin/env bash
# site_cli_e2e.sh — an agent builds a website and sends it through the Antfarm
# (2026-12-22; main/site_cli.hpp, domain/site_build.hpp, app/farm_host.hpp).
#
# What Hormiga Pagina's Websites screen does, as an agent does it:
#   - `site templates`, `site new --template`: a website, marked as one, so the
#     Antfarm files it with the websites (it filed them as newsletters before);
#   - pages and blocks: `site page add`, `add`, `set`, `move`, `rm`, `outline`;
#   - the theme, and `site check` reading the recipe's checklist off the model;
#   - `site connect` before and after the Antfarm exists, and with a web domain;
#   - `site preview` builds THIS site (a second one takes the local domain over);
#   - `site publish` is refused without the grant, rehearsed with
#     --dry-run-effects, and a second website is refused a web domain that
#     already publishes one.
# Everything per user is in a sandbox (HORMIGA_DATA_DIR, RANCHO_*_DIR).
#
#   site_cli_e2e.sh <bin dir>
set -u
BIN="$(cd "$1" && pwd)"   # absolute: the test works in its sandbox
CLI="$BIN/voidhormiga-cli"; [ -x "$CLI.exe" ] && CLI="$CLI.exe"
native() { if command -v cygpath > /dev/null; then cygpath -m "$1"; else echo "$1"; fi; }
E="$(native "$(mktemp -d)")"
export HORMIGA_DATA_DIR="$E/data" RANCHO_CACHE_DIR="$E/cache" RANCHO_KEEP_DIR="$E/keep"
unset HORMIGA_PROFILE_DIR
cd "$E" || exit 1
ok=1
pass() { echo "PASS $1"; }
fail() { echo "FAIL $1"; ok=0; }
S="$E/org.state.json"
h() { "$CLI" --state "$S" "$@"; }
PYTHON=$(command -v python3 || command -v python)

h mantle new demo-org > /dev/null 2>&1   # the organization's data: what the Antfarm separates

"$CLI" site templates 2> /dev/null | grep -q community-hub && pass "site templates, with no database" || fail "site templates"
h site blocks 2> /dev/null | grep -q hero && pass "site blocks" || fail "site blocks"
h site add nowhere-site text > /dev/null 2>&1 && fail "a block on no site was not refused" || pass "a block on no site is refused"

h site new "Our Garden" --template community-hub > "$E/new.txt" 2>&1 && grep -q "our-garden" "$E/new.txt" \
  && pass "site new --template" || { fail "site new --template"; cat "$E/new.txt"; }
h site list --json > "$E/list.json" 2> /dev/null
"$PYTHON" - "$E/list.json" << 'PY'
import json, sys
d = json.load(open(sys.argv[1], encoding="utf-8"))
s = [x for x in d if x["site"] == "our-garden"]
assert s and s[0]["title"] == "Our Garden" and s[0]["pages"] >= 2 and s[0]["blocks"] > 5, d
PY
[ $? = 0 ] && pass "site list sees it, with its pages and blocks" || { fail "site list"; cat "$E/list.json"; }

h site page our-garden add volunteer --title-en Volunteer --title-es Voluntariado > /dev/null 2>&1
h site add our-garden narrative --page volunteer text_en=Come_help text_es=Ven_a_ayudar > /dev/null 2>&1
h site add our-garden hero --page volunteer title_en=Help title_es=Ayuda > /dev/null 2>&1
h site outline our-garden --json > "$E/o1.json" 2> /dev/null
"$PYTHON" - "$E/o1.json" << 'PY'
import json, sys
d = json.load(open(sys.argv[1], encoding="utf-8"))
p = [x for x in d["pages"] if x["slug"] == "volunteer"]
assert p, d
kinds = [b["block"] for b in sorted(p[0]["blocks"], key=lambda b: b["row"])]
assert kinds == ["narrative", "hero"], kinds
PY
[ $? = 0 ] && pass "site page add, site add: a page and its blocks, in order" || { fail "page and blocks"; cat "$E/o1.json"; }

hero=$("$PYTHON" -c "import json,sys; d=json.load(open(sys.argv[1])); p=[x for x in d['pages'] if x['slug']=='volunteer'][0]; print(sorted(p['blocks'], key=lambda b: b['row'])[1]['name'])" "$E/o1.json")
text=$("$PYTHON" -c "import json,sys; d=json.load(open(sys.argv[1])); p=[x for x in d['pages'] if x['slug']=='volunteer'][0]; print(sorted(p['blocks'], key=lambda b: b['row'])[0]['name'])" "$E/o1.json")
h site move our-garden "$hero" up > /dev/null 2>&1
h site set our-garden "$hero" title_en=Lend_a_hand > /dev/null 2>&1
h site outline our-garden --json > "$E/o2.json" 2> /dev/null
"$PYTHON" - "$E/o2.json" "$hero" << 'PY'
import json, sys
d = json.load(open(sys.argv[1], encoding="utf-8"))
p = [x for x in d["pages"] if x["slug"] == "volunteer"][0]
first = sorted(p["blocks"], key=lambda b: b["row"])[0]
assert first["name"] == sys.argv[2] and first["says"] == "Lend_a_hand", first
PY
[ $? = 0 ] && pass "site move up, site set" || { fail "move and set"; cat "$E/o2.json"; }
h site rm our-garden "$text" > /dev/null 2>&1
h site outline our-garden 2> /dev/null | grep -q "$text" && fail "site rm left the block" || pass "site rm"

h site theme our-garden accent=#2a7 > /dev/null 2>&1
h site theme our-garden 2> /dev/null | grep -q "2a7" && pass "site theme sets and shows" || fail "site theme"

h site check our-garden > "$E/check.txt" 2>&1
grep -q "\[" "$E/check.txt" && pass "site check reads the checklist off the model" || { fail "site check"; cat "$E/check.txt"; }

h site connect our-garden 2>&1 | grep -qi "antfarm" && pass "site connect, no Antfarm yet, says so" || fail "connect without a farm"
h farm init > /dev/null 2>&1
h site connect our-garden > "$E/c1.txt" 2>&1
grep -q "no web domain yet" "$E/c1.txt" && pass "site connect: in the Antfarm, no web domain yet" || { fail "connect"; cat "$E/c1.txt"; }
h farm add web-domain garden-web host=github target=someone/garden > /dev/null 2>&1
h site connect our-garden > "$E/c2.txt" 2>&1
grep -q "garden-web" "$E/c2.txt" && pass "site connect wires the web domain" || { fail "connect to the web domain"; cat "$E/c2.txt"; }

h --allow-effects=farm-preview site preview our-garden > "$E/pv1.txt" 2>&1
# the folder it says it built into (a find picked another index.html first on Linux: directory order)
out=$(sed -n 's/^built into \(.*\):$/\1/p' "$E/pv1.txt" | head -1)
idx="$out/index.html"
[ -n "$out" ] && grep -q "<title>Our Garden" "$idx" && pass "site preview builds it" || { fail "site preview"; cat "$E/pv1.txt"; }

h site publish our-garden > "$E/pub.txt" 2>&1 && fail "publish ran without the grant" \
  || { grep -q "PUBLISHES" "$E/pub.txt" && pass "site publish is refused without the grant, with what it would do" || { fail "refused, but not for that"; cat "$E/pub.txt"; }; }
h --dry-run-effects site publish our-garden 2> /dev/null | grep -q "rehearsed: .* garden-web" \
  && pass "site publish --dry-run-effects rehearses it" || fail "the rehearsal"

h site new "Second Site" > /dev/null 2>&1
h site connect second-site > "$E/c3.txt" 2>&1
grep -q "already publishes" "$E/c3.txt" && pass "a second website is refused a web domain that publishes one" || { fail "two on one domain"; cat "$E/c3.txt"; }
h --allow-effects=farm-preview site preview second-site > "$E/pv2.txt" 2>&1
grep -q "<title>Second Site" "$idx" && pass "a second site's preview takes the local domain over" || { fail "the second preview"; cat "$E/pv2.txt"; }

h undo > /dev/null 2>&1
h site list 2> /dev/null | grep -q our-garden && pass "the sites are still there after an undo" || fail "undo"

[ $ok = 1 ] && { echo "all passed"; cd /; rm -rf "$E"; exit 0; }
echo "kept: $E"
exit 1
