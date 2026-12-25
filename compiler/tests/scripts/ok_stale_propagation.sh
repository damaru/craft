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
# it rewrites them; the top unit's own `.crafti` is written last by the driver
# with no trace line, so its mtime is compared against b's.
set -eu

export CRAFT_IN_TREE_SCI=1
. "$(dirname "$0")/lib.sh"

S=$(sc_craft)
sc_need_craft
D=$(mktemp -d "${TMPDIR:-/tmp}/craft-stale_propagation.XXXXXX")
trap 'rm -rf "$D"' EXIT HUP INT TERM
cd "$D"

cat >c.craft <<'EOF'
pub const C: i32 = 1;
EOF
cat >b.craft <<'EOF'
include("c.craft");
pub fn bval() -> i32 { return C; }
EOF
cat >d.craft <<'EOF'
pub const D: i32 = 9;
EOF
cat >a.craft <<'EOF'
include("b.craft");
include("d.craft");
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

run a.craft
[ -f a.crafti ] || fail "a.crafti was not written"
writes >cold.order
for u in b.crafti c.crafti d.crafti; do
    grep -qx "$u" cold.order || fail "$u was not built for a"
done
lc=$(grep -n '^c\.crafti$' cold.order | cut -d: -f1)
lb=$(grep -n '^b\.crafti$' cold.order | cut -d: -f1)
[ "$lc" -lt "$lb" ] || fail "c was not built before b (order: $(tr '\n' ' ' <cold.order))"

cp a.crafti a.0
cp b.crafti b.0
cp c.crafti c.0
cp d.crafti d.0

# --- 2. a change in c propagates to b, but not to d --------------------

cat >c.craft <<'EOF'
pub const C: i32 = 2;
EOF

# Refresh the unit whose source changed; its interface is the new input the
# importer's staleness check hashes.
run c.craft
cmp -s c.crafti c.0 && fail "c interface was not rewritten after its source changed"
cp c.crafti c.1

run a.craft
writes >prop.order
[ "$(cat prop.order)" = b.crafti ] ||
    fail "expected only b rebuilt, got: $(tr '\n' ' ' <prop.order)"

cmp -s b.crafti b.0 && fail "b was not rebuilt although c's interface changed"
cmp -s c.crafti c.1 || fail "c was rebuilt although it was unchanged"
cmp -s d.crafti d.0 || fail "d was rebuilt although it was unchanged"
cmp -s a.crafti a.0 && fail "a was not rewritten against the new b"

# a is written after its dependencies resolve.
[ ! a.crafti -ot b.crafti ] || fail "a.crafti is older than b.crafti"

# --- 3. a stable tree rebuilds nothing ---------------------------------

run a.craft
writes >again.order
[ -s again.order ] && fail "an unchanged tree rebuilt: $(tr '\n' ' ' <again.order)"
cmp -s a.crafti a.0 && fail "a.crafti should carry the new b hash"

cp a.crafti a.2
run a.craft
cmp -s a.crafti a.2 || fail "a.crafti is not deterministic across rebuilds"
