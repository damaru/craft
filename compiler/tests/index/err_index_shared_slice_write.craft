// q: Q77
// A shared []i32 slice is read-only, so its element write is E003.
// expect: E003 line 7 col 6
fn f() -> void {
    var a: [4]i32 = [1, 2, ..];
    var s: []i32 = a[0..2];
    s[0] = 1;
}
