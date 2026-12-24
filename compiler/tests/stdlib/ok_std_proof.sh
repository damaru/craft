#!/bin/sh
# Runtime smoke and conflict-regression test for std/proof descriptors.
# Also checks that the placeholder verdict enum is gone: the normative
# compile-time verdict is a compiler built-in, not a module type.
set -u
. "$(dirname "$0")/lib.sh"
std_case ok_std_proof "$(dirname "$0")/fixtures/ok_std_proof.craft" \
    --exit 0 --out ""
sc_name=ok_std_proof_verdict_absent
CRAFT=$(sc_craft)
sc_need_craft || exit 1
D=$(sc_scratch stdlib-proof-conflict)
sc_trap_rm "$D"
cat >"$D/neg.craft" <<'NEG'
use p = include(std/proof.craft);
fn main() -> i32 {
    const _ = p.VerdictKind;
    return 0;
}
NEG
out=$("$CRAFT" check --sci-dir "$D/sci" "$D/neg.craft" 2>&1)
rc=$?
if [ "$rc" -eq 0 ]; then
    printf 'FAIL ok_std_proof: module still exports placeholder verdict enum\n' >&2
    exit 1
fi
printf '%s\n' "$out" | grep -q 'E200' || {
    printf 'FAIL ok_std_proof: absent verdict enum did not produce E200:\n%s\n' "$out" >&2
    exit 1
}
printf 'PASS %s\n' "$sc_name"
