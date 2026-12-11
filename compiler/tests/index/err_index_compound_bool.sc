// q: Q22
// A bool array element has no `+`; compound assignment is E300.
// expect: E300 line 6 col 5
fn f() -> void {
    var a: [4]bool = [true, ..];
    a[0] += 1;
}
