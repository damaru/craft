#!/bin/sh
# Configuration staleness (M2c c38): each of --ptr-bits, --release, --cc and
# --test-mode changes the configuration hash, makes an existing interface
# stale (SW_CFG), and reverting the option makes it current again.
# `check` and `compile` must build the same configuration: the interface one
# writes is current for the other, and an option both cannot honour fails
# both with the same status (D-M4).
set -u

HERE=$(cd "$(dirname "$0")" && pwd)
export CRAFT_IN_TREE_SCI=1
. "$HERE/lib.sh"

CRAFT=$(sc_craft)
D=$(mktemp -d "${TMPDIR:-/tmp}/craft-stale-config.XXXXXX") || exit 2
trap 'rm -rf "$D"' EXIT HUP INT TERM

fail() {
    printf 'FAIL ok_stale_config: %s\n' "$*" >&2
    exit 1
}

printf 'pub const D: i32 = 2;\n' >"$D/dep.craft"
printf 'include("dep.craft");\nfn f() -> i32 { return D; }\n' >"$D/main.craft"

# A stand-in C compiler: cc_probe runs it with -dM -E and reads the macros.
cat >"$D/cc" <<'EOF'
#!/bin/sh
printf '%s\n' \
    '#define __GNUC__ 12' \
    '#define __GNUC_MINOR__ 3' \
    '#define __GNUC_PATCHLEVEL__ 0' \
    '#define __FLT_EVAL_METHOD__ 0'
EOF
chmod +x "$D/cc"

hash_now() { # hash_now [OPTION...]: build dep and print its configuration hash
    if ! sc_cmd "$SC_TIMEOUT" "$CRAFT" compile "$@" "$D/dep.craft" >"$D/b.out" 2>"$D/b.err"; then
        fail "compile dep with '$*' failed: $(cat "$D/b.err")"
    fi
    h=$(sed -n 's/.*(hash "\([0-9a-f][0-9a-f]*\)").*/\1/p' "$D/dep.crafti" | head -n 1)
    [ -n "$h" ] || fail "no configuration hash in dep.crafti after '$*'"
    printf '%s\n' "$h"
}

import_run() { # import_run [OPTION...]: rebuild main, which imports dep
    sc_cmd "$SC_TIMEOUT" "$CRAFT" compile --no-rebuild "$@" "$D/main.craft" >"$D/r.out" 2>"$D/r.err"
}

exercise() { # exercise LABEL [OPTION...]
    label=$1
    shift
    base=$(hash_now)
    changed=$(hash_now "$@")
    [ "$base" != "$changed" ] || fail "$label: configuration hash did not change"

    hash_now >/dev/null
    import_run "$@"
    [ $? -ne 0 ] || fail "$label: a stale interface was accepted"
    grep -q 'configuration changed' "$D/r.err" ||
        fail "$label: no SW_CFG reason in: $(cat "$D/r.err")"

    import_run
    [ $? -eq 0 ] || fail "$label: reverting the option did not become current: $(cat "$D/r.err")"
}
exercise '--ptr-bits' --ptr-bits=32
exercise '--release' --release
exercise '--cc' --cc "$D/cc"
exercise '--test-mode' --test-mode

# `check` writes dep.crafti too; the hash it records must be the one `compile`
# computes, or alternating the two commands rebuilds the same interface and
# --no-rebuild calls it stale.
hash_now >/dev/null
if ! sc_cmd "$SC_TIMEOUT" "$CRAFT" check --test-mode "$D/main.craft" >"$D/c.out" 2>"$D/c.err"; then
    fail "check --test-mode failed: $(cat "$D/c.err")"
fi
import_run --test-mode
[ $? -eq 0 ] || fail "compile after check judged its interface stale: $(cat "$D/r.err")"
if ! sc_cmd "$SC_TIMEOUT" "$CRAFT" compile --test-mode "$D/main.craft" >"$D/b.out" 2>"$D/b.err"; then
    fail "compile --test-mode failed: $(cat "$D/b.err")"
fi
sc_cmd "$SC_TIMEOUT" "$CRAFT" check --no-rebuild --test-mode "$D/main.craft" >"$D/c.out" 2>"$D/c.err"
[ $? -eq 0 ] || fail "check after compile judged its interface stale: $(cat "$D/c.err")"

# An option neither command can honour is refused by both, with status 2.
for cmd in check compile; do
    sc_cmd "$SC_TIMEOUT" "$CRAFT" "$cmd" --ptr-bits 33 "$D/main.craft" >"$D/p.out" 2>"$D/p.err"
    st=$?
    [ "$st" -eq 2 ] || fail "$cmd --ptr-bits 33 exited $st, wanted 2: $(cat "$D/p.err")"
    grep -q -- '--ptr-bits needs 32 or 64' "$D/p.err" ||
        fail "$cmd --ptr-bits 33 said: $(cat "$D/p.err")"
done
