// dump: hir
// q: Q80
// `a[0] += 1` keeps the compound assignment shape over the index place.
fn f() -> void {
    var a: [4]i32 = [1, 2, ..];
    a[0] += 1;
}
