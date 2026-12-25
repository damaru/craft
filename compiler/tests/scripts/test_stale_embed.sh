#!/bin/sh
# stale-embed (M2g g32): an interface's `@embeds` record is the whole truth
# about an embedded file, and staleness re-checks every part of it.
#
#   1. a file embedded through the second `-I` directory is recorded as
#      `(embed "data.txt" (root 2) (len N) (sha "..."))`, and neither the
#      embedded bytes nor an absolute path appear anywhere in the `.crafti`;
#   2. changing the content makes the interface stale (SW_EMBED, E404 under
#      --no-rebuild) and the rebuild records the new length and hash;
#   3. removing the file is stale as well, and a plain rebuild reports E610
#      instead of silently keeping the old interface;
#   4. adding an earlier -I root changes the recorded root, and the rebuild
#      records the file found through the new root;
#   5. the record lives in the providing unit's interface, and an importing
#      unit's `@imports` hash follows the rebuilt interface.
#
# All commands run from the scratch directory with relative paths, so the
# "no absolute path" assertion is about what the compiler writes, not about
# how the test named its arguments.
set -eu
export CRAFT_IN_TREE_SCI=1
. "$(dirname "$0")/lib.sh"

SC=$(sc_craft)
sc_need_craft
D=$(sc_scratch stale-embed-g32)
sc_trap_rm "$D"

fail() {
    printf 'FAIL stale-embed: %s\n' "$*" >&2
    exit 1
}

run_ok() {
    sc_cmd "$SC_TIMEOUT" "$@" || fail "command failed: $*"
}

# The embed sha (there is one record in the files this script inspects) and
# the hash of the imported interface.
embed_sha() {
    sed -n 's/.*(sha "\([0-9a-f][0-9a-f]*\)").*/\1/p' "$1" | head -n 1
}
import_sci() {
    sed -n 's/.*(sci "\([0-9a-f][0-9a-f]*\)").*/\1/p' "$1" | head -n 1
}

expect_stale() { # expect_stale PATTERN ARGS...
    _pat=$1
    shift
    if _out=$(sc_cmd "$SC_TIMEOUT" "$@" 2>&1); then
        fail "--no-rebuild accepted a stale interface"
    fi
    printf '%s\n' "$_out" | grep -q "$_pat" ||
        fail "stale reason missing '$_pat': $_out"
}

no_bytes_or_abs() { # no_bytes_or_abs PAYLOAD
    for _f in $(find . -name '*.crafti'); do
        if grep -Fq "$1" "$_f"; then
            fail "$_f stores embedded bytes"
        fi
        if grep -Fq "$D" "$_f"; then
            fail "$_f stores an absolute path: $(grep -F "$D" "$_f" | head -n 1)"
        fi
    done
}

PAYLOAD1='EMBED_PAYLOAD_ALPHA_93k2'
PAYLOAD2='EMBED_PAYLOAD_BETA_41q7_EXTRA'
PAYLOAD3='EMBED_PAYLOAD_GAMMA_8080'

mkdir -p "$D/std" "$D/a" "$D/b" "$D/c" "$D/app"
cp "$SC_ROOT/std/meta.craft" "$D/std/meta.craft"
printf '%s' "$PAYLOAD1" >"$D/b/data.txt"

cat >"$D/app/dep.craft" <<'DEP'
use meta = include(meta.craft);
pub const DATA: []u8 = meta.embed("data.txt");
pub fn first() -> i32 { return DATA[0] as i32; }
DEP
cat >"$D/app/main.craft" <<'MAIN'
include("dep.craft");
fn f() -> i32 { return first(); }
MAIN

cd "$D"

run_ok "$SC" compile --std-dir std -I a -I b app/main.craft
[ -f app/dep.crafti ] || fail "compile did not write app/dep.crafti"
len1=$(wc -c <b/data.txt | tr -d ' ')
sha1=$(embed_sha app/dep.crafti)
[ -n "$sha1" ] || fail "no embed sha in app/dep.crafti"

grep -q '(@embeds' app/dep.crafti || fail "app/dep.crafti has no @embeds section"
grep -Fq "(embed \"data.txt\" (root 2) (len $len1)" app/dep.crafti ||
    fail "embed record is not root 2 / len $len1: $(grep embed app/dep.crafti)"
if grep -q '(@embeds' app/main.crafti; then
    fail "the embed record was written to the importing unit"
fi
import1=$(import_sci app/main.crafti)
[ -n "$import1" ] || fail "app/main.crafti records no import interface hash"

# The `.crafti` holds no embedded bytes and no absolute path.
no_bytes_or_abs "$PAYLOAD1"

run_ok "$SC" check --std-dir std -I a -I b --no-rebuild app/main.craft

# --- 2. embedded content change ---------------------------------------

printf '%s' "$PAYLOAD2" >b/data.txt
expect_stale 'embedded file changed: data.txt' \
    "$SC" check --std-dir std -I a -I b --no-rebuild app/main.craft
[ "$(embed_sha app/dep.crafti)" = "$sha1" ] ||
    fail "the stale interface was rewritten before a rebuild"

run_ok "$SC" compile --std-dir std -I a -I b app/main.craft
len2=$(wc -c <b/data.txt | tr -d ' ')
sha2=$(embed_sha app/dep.crafti)
[ "$sha2" != "$sha1" ] || fail "rebuild kept the old embed sha"
grep -Fq "(embed \"data.txt\" (root 2) (len $len2)" app/dep.crafti ||
    fail "rebuild kept the old length: $(grep embed app/dep.crafti)"
import2=$(import_sci app/main.crafti)
[ "$import2" != "$import1" ] ||
    fail "the importing unit's @imports hash did not follow the rebuilt interface"
run_ok "$SC" check --std-dir std -I a -I b --no-rebuild app/main.craft
no_bytes_or_abs "$PAYLOAD2"

# --- 3. the embedded file is removed ----------------------------------

rm b/data.txt
expect_stale 'embedded file changed: data.txt' \
    "$SC" check --std-dir std -I a -I b --no-rebuild app/main.craft
if _out=$(sc_cmd "$SC_TIMEOUT" "$SC" check --std-dir std -I a -I b app/main.craft 2>&1); then
    fail "the rebuild succeeded with the embedded file removed"
fi
printf '%s\n' "$_out" | grep -q 'E610' ||
    fail "the failed rebuild did not report E610: $_out"
printf '%s\n' "$_out" | grep -q "data.txt" ||
    fail "the failed rebuild did not name the file: $_out"
[ "$(embed_sha app/dep.crafti)" = "$sha2" ] ||
    fail "the failed rebuild overwrote the interface"
printf '%s' "$PAYLOAD2" >b/data.txt

# --- 4. the root selected by -I changes --------------------------------

# `-I c -I a -I b` makes c the first root; the record moves from root 2 to
# root 1 and the bytes come from c/data.txt instead of b/data.txt.
printf '%s' "$PAYLOAD3" >c/data.txt
expect_stale 'embedded file changed: data.txt' \
    "$SC" check --std-dir std -I c -I a -I b --no-rebuild app/main.craft
run_ok "$SC" compile --std-dir std -I c -I a -I b app/main.craft
len3=$(wc -c <c/data.txt | tr -d ' ')
sha3=$(embed_sha app/dep.crafti)
[ "$sha3" != "$sha2" ] || fail "the new -I root did not change the embed sha"
grep -Fq "(embed \"data.txt\" (root 1) (len $len3)" app/dep.crafti ||
    fail "rebuild did not record the new root: $(grep embed app/dep.crafti)"
run_ok "$SC" check --std-dir std -I c -I a -I b --no-rebuild app/main.craft
no_bytes_or_abs "$PAYLOAD3"

printf 'stale-embed: ok\n'
