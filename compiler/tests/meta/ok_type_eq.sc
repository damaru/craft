// mode: run
// exit: 0
// q: Q199 Q118
// CT-M3: HX_BINARY had no CV_TYPE case, so comparing two types at compile
// time fell through to ct_arith_bin and reported E601 "arithmetic on a
// non-integer" (`same(i32, i32)` below).  spec/language.md §4.8 defines type
// equality -- the same type constructor, or the same name for a primitive or
// declared type, with equal term arguments -- and §3.2 makes a comparison
// that needs a term with no normal form "type not comparable" (E501) instead
// of a mismatch.  So `==`/`!=` on two `type` values is the defined
// comparison, and a type compared with a value is E501
// (err_type_cmp_value.sc).
use m = include("../../std/meta.sc");

struct P { x: i32 }

comptime fn same(A: type, B: type) -> bool {
    return A == B;
}

comptime fn probe() -> i32 {
    if !same(i32, i32) { return 1; }
    if same(i32, u8) { return 2; }
    if !same(P, P) { return 3; }
    if same(P, i32) { return 4; }
    if !same([]u8, []u8) { return 5; }
    if same([3]i32, [4]i32) { return 6; }
    if !same([3]i32, [3]i32) { return 7; }
    return 0;
}

fn main() -> i32 {
    return probe();
}
