#!/bin/sh
# stale-embed: an `embed` records the *index* of the search root it came from,
# and the staleness rule re-reads the file through that same root.
#
# Every root above 0 used to be written as the word `include` and read back as
# 1, so a file embedded from the second `-I` directory was looked for in the
# first one: the unit was stale on every run and --no-rebuild was an error.
#
#   1. the embed comes from the second -I directory, is recorded as root 2,
#      and --no-rebuild accepts the interface;
#   2. the embedded file's content change is SW_EMBED and the rebuild picks
#      the new bytes up.

set -eu
export CRAFT_IN_TREE_SCI=1
. "$(dirname "$0")/lib.sh"

SC=$(sc_craft)
sc_need_craft
D=$(sc_scratch stale-embed)

fail() {
    printf 'FAIL: %s\n' "$*" >&2
    exit 1
}

run_ok() {
    sc_cmd "$SC_TIMEOUT" "$@" || fail "command failed: $*"
}

A=$D/a
B=$D/b
APP=$D/app
mkdir -p "$A" "$B" "$APP"
# A private copy of the std unit this case includes: compiling it under
# --std-dir writes its .sci beside the source, and the real compiler/std is
# shared with every other test running in parallel.
STD=$D/std
mkdir -p "$STD"
cp "$SC_ROOT/std/meta.craft" "$STD/meta.craft"
printf 'hello\n' >"$B/data.txt"

cat >"$APP/dep.craft" <<'DEP'
use meta = include(meta.craft);
pub const DATA: []u8 = meta.embed("data.txt");
DEP
printf 'include("dep.craft");\nfn f() -> i32 { return DATA[0] as i32; }\n' >"$APP/main.craft"

run_ok "$SC" compile --std-dir "$STD" -I "$A" -I "$B" "$APP/main.craft"
grep -q '(embed "data.txt" (root 2)' "$APP/dep.crafti" ||
    fail "the second -I root is not recorded: $(grep embed "$APP/dep.crafti")"
run_ok "$SC" --std-dir "$STD" -I "$A" -I "$B" --no-rebuild check "$APP/main.craft"

# --- the embedded bytes are still a dependency -------------------------

printf 'hello!\n' >"$B/data.txt"
if _out=$(sc_cmd "$SC_TIMEOUT" "$SC" --std-dir "$STD" -I "$A" -I "$B" --no-rebuild \
    check "$APP/main.craft" 2>&1); then
    fail "--no-rebuild accepted an interface whose embedded file changed"
fi
printf '%s\n' "$_out" | grep -q 'embedded file changed' ||
    fail "missing SW_EMBED reason: $_out"

run_ok "$SC" --std-dir "$STD" -I "$A" -I "$B" check "$APP/main.craft"
run_ok "$SC" --std-dir "$STD" -I "$A" -I "$B" --no-rebuild check "$APP/main.craft"

printf 'stale-embed: ok\n'
