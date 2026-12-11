#!/bin/sh
# Staleness propagates along imports (M2c c37, Requirement 12).
#
# Graph: a imports b, b imports c, and a also imports d (which does not
# depend on c).  Two things are checked:
#
#   1. Building a from nothing compiles its dependencies first and in
#      topological order: c before b, everything before a.
#   2. After c's source changes, rebuilding a rebuilds the units whose
#      recorded import hash went stale (b) and leaves the unchanged ones
#      (c, d) alone.  A second rebuild then leaves every interface alone.
#
# `--trace-io` names every interface `ensure_current` rewrites, in the order
# it rewrites them; the top unit's own `.sci` is written last by the driver
# with no trace line, so its mtime is compared against b's.
set -eu

. "$(dirname "$0")/lib.sh"

S=$(sc_safec)
sc_need_safec
D=$(mktemp -d "${TMPDIR:-/tmp}/safec-stale_propagation.XXXXXX")
trap 'rm -rf "$D"' EXIT HUP INT TERM
cd "$D"

cat >c.sc <<'EOF'
pub const C: i32 = 1;
EOF
cat >b.sc <<'EOF'
include("c.sc");
pub fn bval() -> i32 { return C; }
EOF
cat >d.sc <<'EOF'
pub const D: i32 = 9;
EOF
cat >a.sc <<'EOF'
include("b.sc");
include("d.sc");
fn main() -> i32 { return bval() + D; }
EOF

fail() {
    printf 'FAIL: %s\n' "$1" >&2
    exit 1
}

# Compile one file, failing the test on any error.  Trace lines go to err.log.
run() {
    if ! sc_cmd "$SC_TIMEOUT" "$S" compile --trace-io "$1" >out.log 2>err.log; then
        printf 'compile %s failed:\n' "$1" >&2
        cat err.log >&2
        exit 1
    fi
}

# Basenames of the interfaces rewritten by the last `run`, in write order.
writes() {
    sed -n 's#.*trace-io: write interface ##p' err.log |
        while IFS= read -r p; do printf '%s\n' "${p##*/}"; done
}

# --- 1. a cold build compiles dependencies first -----------------------

run a.sc
[ -f a.sci ] || fail "a.sci was not written"
writes >cold.order
for u in b.sci c.sci d.sci; do
    grep -qx "$u" cold.order || fail "$u was not built for a"
done
lc=$(grep -n '^c\.sci$' cold.order | cut -d: -f1)
lb=$(grep -n '^b\.sci$' cold.order | cut -d: -f1)
[ "$lc" -lt "$lb" ] || fail "c was not built before b (order: $(tr '\n' ' ' <cold.order))"

cp a.sci a.0
cp b.sci b.0
cp c.sci c.0
cp d.sci d.0

# --- 2. a change in c propagates to b, but not to d --------------------

cat >c.sc <<'EOF'
pub const C: i32 = 2;
EOF

# Refresh the unit whose source changed; its interface is the new input the
# importer's staleness check hashes.
run c.sc
cmp -s c.sci c.0 && fail "c interface was not rewritten after its source changed"
cp c.sci c.1

run a.sc
writes >prop.order
[ "$(cat prop.order)" = b.sci ] ||
    fail "expected only b rebuilt, got: $(tr '\n' ' ' <prop.order)"

cmp -s b.sci b.0 && fail "b was not rebuilt although c's interface changed"
cmp -s c.sci c.1 || fail "c was rebuilt although it was unchanged"
cmp -s d.sci d.0 || fail "d was rebuilt although it was unchanged"
cmp -s a.sci a.0 && fail "a was not rewritten against the new b"

# a is written after its dependencies resolve.
[ ! a.sci -ot b.sci ] || fail "a.sci is older than b.sci"

# --- 3. a stable tree rebuilds nothing ---------------------------------

run a.sc
writes >again.order
[ -s again.order ] && fail "an unchanged tree rebuilt: $(tr '\n' ' ' <again.order)"
cmp -s a.sci a.0 && fail "a.sci should carry the new b hash"

cp a.sci a.2
run a.sc
cmp -s a.sci a.2 || fail "a.sci is not deterministic across rebuilds"
