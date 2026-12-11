// q: Q139
// A non-integer range bound is E300.
// expect: E300 line 6 col 16
fn f() -> void {
    var a: [4]i32 = [1, 2, ..];
    const s = a[true..2];
}
