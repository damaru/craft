// q: Q22
// Constant index 4 of a [4]i32 is out of range (E300).
// expect: E300 line 6 col 13
fn f() -> i32 {
    const a: [4]i32 = [1, 2, ..];
    return a[4];
}
