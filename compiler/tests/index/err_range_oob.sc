// q: Q139
// A constant range end past the array length is E300.
// expect: E300 line 6 col 16
fn f() -> void {
    var a: [4]i32 = [1, 2, ..];
    const s = a[0..5];
}
