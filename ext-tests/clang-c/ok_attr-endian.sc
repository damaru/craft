// source: refs/rust/src/llvm-project/clang/test/Sema/attr-endian.c
// tags: sema
// review: fixed E401 migration: 1 read-only global `p1` became const
// c-note: upstream expects only a warning that the unknown `endian`
// attribute is ignored on a variable. SafeC has no attributes, so the
// variable is a plain item-level var. Added main returning 0 (upstream is
// -fsyntax-only, no main).
const p1: i32 = 0;

fn main() -> i32 {
    if (p1 != 0) { return 1; }
    return 0;
}
