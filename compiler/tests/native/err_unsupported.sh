#!/bin/sh
# Native slice n07: an unsupported construct fails loudly.
#
# A closure is typed by M3 but the N0 emitter cannot lower one.  `craft build`
# must exit 1 with E600-slice naming the failure, must not crash, must not
# link a binary and must not leave an invalid C translation unit behind.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_unsup)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS err_unsupported: %s\n' "$1"; }
bad() {
    printf 'FAIL err_unsupported: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/unsup.craft" <<'EOF'
fn main() -> i32 {
    const f = (x: i32) -> i32 => x + 1;
    return f(2);
}
EOF

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --build-dir "$TMP/build" "$TMP/unsup.craft" -o "$TMP/unsup" \
    >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?

if [ "$rc" -eq 1 ]; then
    pass "craft build exits 1"
else
    bad "craft build exited $rc, wanted 1 (a crash or success is a bug)"
fi

if grep -q 'E600-slice' "$TMP/build.err"; then
    pass "stderr names E600-slice"
else
    bad "no E600-slice on stderr: $(tr '\n' ' ' <"$TMP/build.err")"
fi

# LE-C1: the comment inside the emitted C names the construct, not only its
# number, so a construct the dispatcher does not know is identifiable from the
# generated text alone.
rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --keep-c --build-dir "$TMP/keep" \
    "$TMP/unsup.craft" -o "$TMP/keep/unsup" >"$TMP/keep.out" 2>"$TMP/keep.err" || rc=$?
if grep -q 'unsupported construct HX_CLOSURE (node kind ' "$TMP/keep/unsup.c" 2>/dev/null; then
    pass "the E600-slice comment names HX_CLOSURE and its kind"
else
    bad "the E600-slice comment does not name the construct"
    grep -h 'E600-slice' "$TMP/keep"/*.c >&2 || true
fi

if [ ! -e "$TMP/unsup" ]; then
    pass "no binary produced"
else
    bad "a binary was produced for an unsupported construct"
fi

if ! ls "$TMP/build"/*.c >/dev/null 2>&1; then
    pass "no C translation unit left behind"
else
    bad "invalid C left in the build dir"
fi

exit "$fail"
