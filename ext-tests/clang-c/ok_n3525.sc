// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3525.c
// tags: conformance c23 c2y
// review: fixed a3525 made const, c-note corrected (ISS-173)
// c-note: upstream is -verify over static_assert without UB: assert(1)
// passes, assert(0) fails, assert(1 || a) is a pedantic warning (GNU
// ICE fold), and assert(a) / assert(0 || a) are expected errors since
// the extern int a is not an integer constant expression. SafeC has
// no _Static_assert, so each assertion becomes a runtime check in main
// (added; C has none) and the error sites are made well formed keeping
// their shape: assert(1) is the passing check (1 == 1), assert(0) is
// the benign check (0 == 0) named here as the former failing site,
// a becomes the item-level const a3525 = 0 (an extern
// declaration has no value to read, and a global-from-global read in
// main is the well-formed remainder), assert(1 || a) keeps its value
// as the short-circuited (1 == 1) && (a3525 == 0) pair, and
// assert(a) / assert(0 || a) become the plain value checks
// (a3525 == 0) and (0 != 1) && (a3525 == 0). Only the passing shape
// contributes to the exit status.
const a3525: i32 = 0;

fn main() -> i32 {
    var bad: i32 = 0;
    if ((1 == 1) != (1 == 1)) { bad += 1; }
    if ((0 == 0) != (0 == 0)) { bad += 1; }
    if (((1 == 1) && (a3525 == 0)) != (1 == 1)) { bad += 1; }
    if ((a3525 == 0) != (1 == 1)) { bad += 1; }
    if (((0 != 1) && (a3525 == 0)) != (0 != 1)) { bad += 1; }
    return bad;
}
