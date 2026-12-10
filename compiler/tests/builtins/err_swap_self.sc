// expect: E300 line 5 col 9
// q: Q78
fn f() -> void {
    var a: i32 = 0;
    swap(^a, ^a);
}
