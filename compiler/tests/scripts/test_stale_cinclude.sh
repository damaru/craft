#!/bin/sh
# stale-cinclude (M2g g33): a `cinclude` record names the header, its root and
# relative path, its SHA-256, the predefined-macro hash and the C compiler
# identity, and the staleness rule re-checks them.
#
#   1. a header in the unit's own directory is recorded with `root file` and
#      its content hash; editing the header (a new SHA-256) makes the
#      interface stale (SW_CINC, E404 under --no-rebuild) and the rebuild
#      records the new hash;
#   2. a `--cc` wrapper that reports another compiler version changes the
#      configuration hash, makes the interface stale and is recorded in the
#      rebuilt interface;
#   3. a `--cc` wrapper that reports the same version with another macro set
#      changes the configuration hash too, and is stale for the same reason.
#
# The wrappers answer `cc_probe`'s `-dM -E -x c /dev/null` with a synthetic
# -dM dump and delegate every other invocation to the real `cc`, so the
# cinclude preprocessing itself keeps working whichever compiler is requested.
set -eu
export CRAFT_IN_TREE_SCI=1
. "$(dirname "$0")/lib.sh"

SC=$(sc_craft)
sc_need_craft
D=$(sc_scratch stale-cinclude-g33)
sc_trap_rm "$D"

fail() {
    printf 'FAIL stale-cinclude: %s\n' "$*" >&2
    exit 1
}

run_ok() {
    sc_cmd "$SC_TIMEOUT" "$@" || fail "command failed: $*"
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

cinc_sha() {
    sed -n 's/.*(cinclude "h\.h".* (sha "\([0-9a-f][0-9a-f]*\)").*/\1/p' "$1" | head -n 1
}
cfg_hash() {
    sed -n 's/.*(config (hash "\([0-9a-f][0-9a-f]*\)").*/\1/p' "$1" | head -n 1
}

# --- wrapper compilers --------------------------------------------------

cat >"$D/cc12" <<'EOF'
#!/bin/sh
for a in "$@"; do
    if [ "$a" = "/dev/null" ]; then
        printf '%s\n' \
            '#define __GNUC__ 12' \
            '#define __GNUC_MINOR__ 3' \
            '#define __GNUC_PATCHLEVEL__ 0' \
            '#define __FLT_EVAL_METHOD__ 0'
        exit 0
    fi
done
exec cc "$@"
EOF
cat >"$D/cc13" <<'EOF'
#!/bin/sh
for a in "$@"; do
    if [ "$a" = "/dev/null" ]; then
        printf '%s\n' \
            '#define __GNUC__ 13' \
            '#define __GNUC_MINOR__ 1' \
            '#define __GNUC_PATCHLEVEL__ 0' \
            '#define __FLT_EVAL_METHOD__ 0'
        exit 0
    fi
done
exec cc "$@"
EOF
# Same version as cc12, one extra predefined macro.
cat >"$D/cc12x" <<'EOF'
#!/bin/sh
for a in "$@"; do
    if [ "$a" = "/dev/null" ]; then
        printf '%s\n' \
            '#define __GNUC__ 12' \
            '#define __GNUC_MINOR__ 3' \
            '#define __GNUC_PATCHLEVEL__ 0' \
            '#define __FLT_EVAL_METHOD__ 0' \
            '#define SC_CC_EXTRA_MACRO 1'
        exit 0
    fi
done
exec cc "$@"
EOF
chmod +x "$D/cc12" "$D/cc13" "$D/cc12x"

cat >"$D/dep.craft.in" <<'DEP'
cinclude("h.h");
pub fn g() -> i32 { return 1; }
DEP
cat >"$D/main.craft.in" <<'MAIN'
include("dep.craft");
fn f() -> i32 { return g(); }
MAIN

unit_dir() { # unit_dir DIR: fresh h.h/dep.craft/main.craft in DIR
    mkdir -p "$1"
    printf '#define CINC_HELLO 1\nint hdr_fn(int);\n' >"$1/h.h"
    cp "$D/dep.craft.in" "$1/dep.craft"
    cp "$D/main.craft.in" "$1/main.craft"
}

cd "$D"

# --- 1. header edit changes the recorded SHA-256 -----------------------

U=hdr
unit_dir "$U"
run_ok "$SC" compile "$U/main.craft"
[ -f "$U/dep.crafti" ] || fail "compile did not write $U/dep.crafti"
grep -Fq '(cinclude "h.h" quoted (found (root file) (rel "h.h"))' "$U/dep.crafti" ||
    fail "the header is not recorded as a file-root cinclude: $(grep cinclude "$U/dep.crafti")"
grep -q '(macros "[0-9a-f]' "$U/dep.crafti" ||
    fail "no predefined-macro hash in the cinclude record"
grep -q '(cc "' "$U/dep.crafti" ||
    fail "no C compiler identity in the cinclude record"
if grep -Fq "$D" "$U/dep.crafti"; then
    fail "the interface stores an absolute path: $(grep -F "$D" "$U/dep.crafti" | head -n 1)"
fi
sha1=$(cinc_sha "$U/dep.crafti")
[ -n "$sha1" ] || fail "no header sha in $U/dep.crafti"
run_ok "$SC" check --no-rebuild "$U/main.craft"

printf '#define CINC_HELLO 1\nint hdr_fn(int, int);\nint hdr_two(int);\n' >"$U/h.h"
expect_stale 'cinclude resolves differently: h.h' \
    "$SC" check --no-rebuild "$U/main.craft"
[ "$(cinc_sha "$U/dep.crafti")" = "$sha1" ] ||
    fail "the stale interface was rewritten before a rebuild"

run_ok "$SC" compile "$U/main.craft"
sha2=$(cinc_sha "$U/dep.crafti")
[ "$sha2" != "$sha1" ] || fail "the rebuild kept the old header sha"
run_ok "$SC" check --no-rebuild "$U/main.craft"

# --- 2. --cc wrapper reporting another version -------------------------

V=ccver
unit_dir "$V"
run_ok "$SC" compile --cc "$D/cc12" "$V/main.craft"
grep -q 'version=12.3.0' "$V/dep.crafti" ||
    fail "the interface does not record the probed version: $(grep '(cc "' "$V/dep.crafti")"
h12=$(cfg_hash "$V/dep.crafti")

expect_stale 'configuration changed' \
    "$SC" compile --no-rebuild --cc "$D/cc13" "$V/main.craft"
grep -q 'version=12.3.0' "$V/dep.crafti" ||
    fail "the stale interface was rewritten before a rebuild"

run_ok "$SC" compile --cc "$D/cc13" "$V/main.craft"
grep -q 'version=13.1.0' "$V/dep.crafti" ||
    fail "the rebuilt interface did not record the new version"
if grep -q 'version=12.3.0' "$V/dep.crafti"; then
    fail "the rebuilt interface still names the old version"
fi
h13=$(cfg_hash "$V/dep.crafti")
[ "$h13" != "$h12" ] || fail "the configuration hash did not change with --cc"
run_ok "$SC" compile --no-rebuild --cc "$D/cc13" "$V/main.craft"

# --- 3. --cc wrapper reporting another macro set (same version) --------

M=ccmac
unit_dir "$M"
run_ok "$SC" compile --cc "$D/cc12" "$M/main.craft"
grep -q 'version=12.3.0' "$M/dep.crafti" ||
    fail "the macro-set case did not start from version 12.3.0"
h12=$(cfg_hash "$M/dep.crafti")

expect_stale 'configuration changed' \
    "$SC" compile --no-rebuild --cc "$D/cc12x" "$M/main.craft"
[ "$(cfg_hash "$M/dep.crafti")" = "$h12" ] ||
    fail "the stale interface was rewritten before a rebuild"

run_ok "$SC" compile --cc "$D/cc12x" "$M/main.craft"
grep -q 'version=12.3.0' "$M/dep.crafti" ||
    fail "the same-version macro-set rebuild changed the recorded version"
h12x=$(cfg_hash "$M/dep.crafti")
[ "$h12x" != "$h12" ] ||
    fail "the predefined-macro set change did not change the configuration hash"
run_ok "$SC" compile --no-rebuild --cc "$D/cc12x" "$M/main.craft"

printf 'stale-cinclude: ok\n'
