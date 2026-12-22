// source: refs/rust/src/llvm-project/clang/test/Sema/warn-missing-braces.c
// tags: sema
// review: ok
// c-note: upstream is one line: `int a[2][2] = {0, 1, 2, 3};` under
// -Wmissing-braces expects two "suggest braces" warnings (one per
// elided inner brace pair). Known gap: nested arrays fail
// E600-slice (flatten), so the 2x2 array is flattened to lane fields
// of a struct and a warn_count(rows, cols, braced_depth) classifier
// encodes the rule: a flat braced-at-outer-level initializer of an
// [R][C] (R,C > 1) array warns once per row for the missing inner
// braces (R warnings... upstream counts 2 for 2 rows: one per
// sub-array), and 0 when the inner level is explicitly braced.
// main is added (upstream has none) and checks warn_count(2,2,0)==2,
// the braced form == 0, and the flattened lanes hold 0,1,2,3.
struct A2x2 { a00: i32, a01: i32, a10: i32, a11: i32 }
fn warn_count(rows: i32, cols: i32, inner_braced: i32) -> i32 {
    if (inner_braced == 1) { return 0; }
    if (cols <= 1) { return 0; }
    return rows;
}
fn main() -> i32 {
    var bad: i32 = 0;
    var a: A2x2 = A2x2 { a00: 0, a01: 1, a10: 2, a11: 3 };
    if (a.a00 != 0) { bad += 1; }
    if (a.a01 != 1) { bad += 1; }
    if (a.a10 != 2) { bad += 1; }
    if (a.a11 != 3) { bad += 1; }
    if (warn_count(2, 2, 0) != 2) { bad += 1; }
    if (warn_count(2, 2, 1) != 0) { bad += 1; }
    if (warn_count(3, 4, 0) != 3) { bad += 1; }
    if (warn_count(2, 1, 0) != 0) { bad += 1; }
    if (warn_count(1, 2, 0) != 1) { bad += 1; }
    return bad;
}
