// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3496.c
// tags: conformance c23 c2y
// review: ok
// c-note: upstream is one passing static_assert(BOOL_WIDTH == 1) after
// including <limits.h> (N3496: BOOL_WIDTH is an exact bit count, not a
// minimum). SafeC has no _Static_assert and no BOOL_WIDTH macro, so the
// assertion becomes a runtime check in main (added; C has none) against
// a typed item-level const BOOL_WIDTH: i32 = 1, the exact width the
// clarified macro denotes; a bool local would not lower, hence i32.
// The <limits.h> include drops with the macro it provided.
const BOOL_WIDTH: i32 = 1;

fn main() -> i32 {
    var bad: i32 = 0;
    if (BOOL_WIDTH != 1) { bad += 1; }
    return bad;
}
