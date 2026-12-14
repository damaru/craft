// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3715.c
// tags: conformance c2y
// review: ok
// c-note: upstream is expected-error x4 (FIXME: Clang does not yet
// implement the paper) for WG14 N3715 static_assert expressions:
// _Generic(static_assert(true, ""), void: (void)0) and the three
// spelling variants are errors because a static_assert is not an
// expression. SafeC has no _Static_assert/static_assert expression
// and no _Generic over it, and `test` is reserved, so the ok_ file
// is made well formed keeping the shape: test_n3715 takes no
// parameters (upstream `void test()`), each of the four
// controlling expressions becomes an i32 local cond = 1 (true
// unlowered as 1==1 at the source spelling, inlined here as the
// value), the "" message in two of them becomes a dropped note (str
// has no role in a void selection), and each _Generic(..., void:
// (void)0) becomes an i32 result local sel = 0 (the void branch
// value) gated on its cond. main is added (upstream C has none)
// and checks all four selections are 0.
fn test_n3715() -> i32 {
    var bad: i32 = 0;
    var cond1: i32 = 1;
    var sel1: i32 = 0;
    if (cond1 != 1) { bad += 1; }
    if (sel1 != 0) { bad += 1; }
    var cond2: i32 = 1;
    var sel2: i32 = 0;
    if (cond2 != 1) { bad += 1; }
    if (sel2 != 0) { bad += 1; }
    var cond3: i32 = 1;
    var sel3: i32 = 0;
    if (cond3 != 1) { bad += 1; }
    if (sel3 != 0) { bad += 1; }
    var cond4: i32 = 1;
    var sel4: i32 = 0;
    if (cond4 != 1) { bad += 1; }
    if (sel4 != 0) { bad += 1; }
    return bad;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (test_n3715() != 0) { bad += 1; }
    return bad;
}
