// q: Q77 Q139
// Slice-element assignment works when the slice_mut type is inferred from
// the exclusive range index (D08's report).
fn f() -> void {
    var a: [4]i32 = [1, 2, ..];
    var p = ^a[0..2];
    p[0] = 1;
}
