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
. "$(dirname "$0")/lib.sh"

SC=$(sc_safec)
sc_need_safec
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

cat >"$D/dep.sc.in" <<'DEP'
cinclude("h.h");
pub fn g() -> i32 { return 1; }
DEP
cat >"$D/main.sc.in" <<'MAIN'
include("dep.sc");
fn f() -> i32 { return g(); }
MAIN

unit_dir() { # unit_dir DIR: fresh h.h/dep.sc/main.sc in DIR
    mkdir -p "$1"
    printf '#define CINC_HELLO 1\nint hdr_fn(int);\n' >"$1/h.h"
    cp "$D/dep.sc.in" "$1/dep.sc"
    cp "$D/main.sc.in" "$1/main.sc"
}

cd "$D"

# --- 1. header edit changes the recorded SHA-256 -----------------------

U=hdr
unit_dir "$U"
run_ok "$SC" compile "$U/main.sc"
[ -f "$U/dep.sci" ] || fail "compile did not write $U/dep.sci"
grep -Fq '(cinclude "h.h" quoted (found (root file) (rel "h.h"))' "$U/dep.sci" ||
    fail "the header is not recorded as a file-root cinclude: $(grep cinclude "$U/dep.sci")"
grep -q '(macros "[0-9a-f]' "$U/dep.sci" ||
    fail "no predefined-macro hash in the cinclude record"
grep -q '(cc "' "$U/dep.sci" ||
    fail "no C compiler identity in the cinclude record"
if grep -Fq "$D" "$U/dep.sci"; then
    fail "the interface stores an absolute path: $(grep -F "$D" "$U/dep.sci" | head -n 1)"
fi
sha1=$(cinc_sha "$U/dep.sci")
[ -n "$sha1" ] || fail "no header sha in $U/dep.sci"
run_ok "$SC" check --no-rebuild "$U/main.sc"

printf '#define CINC_HELLO 1\nint hdr_fn(int, int);\nint hdr_two(int);\n' >"$U/h.h"
expect_stale 'cinclude resolves differently: h.h' \
    "$SC" check --no-rebuild "$U/main.sc"
[ "$(cinc_sha "$U/dep.sci")" = "$sha1" ] ||
    fail "the stale interface was rewritten before a rebuild"

run_ok "$SC" compile "$U/main.sc"
sha2=$(cinc_sha "$U/dep.sci")
[ "$sha2" != "$sha1" ] || fail "the rebuild kept the old header sha"
run_ok "$SC" check --no-rebuild "$U/main.sc"

# --- 2. --cc wrapper reporting another version -------------------------

V=ccver
unit_dir "$V"
run_ok "$SC" compile --cc "$D/cc12" "$V/main.sc"
grep -q 'version=12.3.0' "$V/dep.sci" ||
    fail "the interface does not record the probed version: $(grep '(cc "' "$V/dep.sci")"
h12=$(cfg_hash "$V/dep.sci")

expect_stale 'configuration changed' \
    "$SC" compile --no-rebuild --cc "$D/cc13" "$V/main.sc"
grep -q 'version=12.3.0' "$V/dep.sci" ||
    fail "the stale interface was rewritten before a rebuild"

run_ok "$SC" compile --cc "$D/cc13" "$V/main.sc"
grep -q 'version=13.1.0' "$V/dep.sci" ||
    fail "the rebuilt interface did not record the new version"
if grep -q 'version=12.3.0' "$V/dep.sci"; then
    fail "the rebuilt interface still names the old version"
fi
h13=$(cfg_hash "$V/dep.sci")
[ "$h13" != "$h12" ] || fail "the configuration hash did not change with --cc"
run_ok "$SC" compile --no-rebuild --cc "$D/cc13" "$V/main.sc"

# --- 3. --cc wrapper reporting another macro set (same version) --------

M=ccmac
unit_dir "$M"
run_ok "$SC" compile --cc "$D/cc12" "$M/main.sc"
grep -q 'version=12.3.0' "$M/dep.sci" ||
    fail "the macro-set case did not start from version 12.3.0"
h12=$(cfg_hash "$M/dep.sci")

expect_stale 'configuration changed' \
    "$SC" compile --no-rebuild --cc "$D/cc12x" "$M/main.sc"
[ "$(cfg_hash "$M/dep.sci")" = "$h12" ] ||
    fail "the stale interface was rewritten before a rebuild"

run_ok "$SC" compile --cc "$D/cc12x" "$M/main.sc"
grep -q 'version=12.3.0' "$M/dep.sci" ||
    fail "the same-version macro-set rebuild changed the recorded version"
h12x=$(cfg_hash "$M/dep.sci")
[ "$h12x" != "$h12" ] ||
    fail "the predefined-macro set change did not change the configuration hash"
run_ok "$SC" compile --no-rebuild --cc "$D/cc12x" "$M/main.sc"

printf 'stale-cinclude: ok\n'
