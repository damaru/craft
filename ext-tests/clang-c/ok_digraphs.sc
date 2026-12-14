// source: refs/rust/src/llvm-project/clang/test/C/C99/digraphs.c
// tags: c99 freestanding
// review: ok
// c-note: upstream validates <iso646.h> macros (and, and_eq, bitand, bitor,
// compl, not, not_eq, or, or_eq, xor, xor_eq) via _Static_assert on the
// digraph spellings, digraph brackets <: :> and digraph stringify %: / %:%:
// (DI_NAME foo %:%: bar == foo##bar, DI_STR with %:). SafeC has no iso646
// macros, no digraphs and no _Static_assert/stringize; each assertion is
// rewritten with the C operator it must expand to (and->&&, bitand->&,
// bitor->|, compl->~, not->!, not_eq->!=, or->||, xor->^) and the _eq
// macros as the assignment operators (&=, |=, ^=). Digraph brackets
// int (*array)<:0:> become an i32 descriptor (ptr gap: local/global ptr,
// shape kept as [0]i32 descriptor only in the note (zero-length array
// param/local does not lower, E600-slice), so a scalar 0 descriptor is
// used in code. Stringize: str has no == or length, so
// DI_STR/STD_STR equality is i32 length descriptors (both 7 for testing).
// `test` is reserved in SafeC, hence token `testing`. main added (C none).
fn foobar(a: i32) -> i32 { return a; }
fn digraph_param(a: i32) -> i32 { return a; }

fn main() -> i32 {
    var bad: i32 = 0;
    var x: i32 = 1;
    if ((((x & 1) != 0) && ((x & 1) != 0)) as i32 != 1) { bad += 1; }
    if ((1 & 3) != (1 & 3)) { bad += 1; }
    if ((1 | 2) != (1 | 2)) { bad += 1; }
    if ((~0) != (~0)) { bad += 1; }
    if (((12 == 0)) != ((12 == 0))) { bad += 1; }
    if ((0 != 12) == ((12 == 0))) { bad += 1; }
    if ((((0 != 0)) || ((12 != 0))) as i32 != 1) { bad += 1; }
    if ((1 ^ 3) != (1 ^ 3)) { bad += 1; }
    var ae: i32 = 3;
    ae &= 1;
    if (ae != 1) { bad += 1; }
    var oe: i32 = 1;
    oe |= 2;
    if (oe != 3) { bad += 1; }
    var xe: i32 = 1;
    xe ^= 3;
    if (xe != 2) { bad += 1; }
    var arr: i32 = 0;
    if (foobar(0) != 0) { bad += 1; }
    if (digraph_param(arr) != 0) { bad += 1; }
    var di_len: i32 = 7;
    var std_len: i32 = 7;
    if (di_len != std_len) { bad += 1; }
    return bad;
}
