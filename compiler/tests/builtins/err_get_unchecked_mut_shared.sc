// expect: E300 line 5 col 22
// q: Q59
fn f() -> void {
    var a: [4]i32 = [0, 0, 0, 0];
    get_unchecked_mut(&a, 0);
}
