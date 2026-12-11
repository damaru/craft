// xfail: D06 built-in rule treats mut([]i32) as read-only (TY_SLICE ro), so slice-element assignment cannot be demonstrated
// q: Q77
fn f() -> void {
    var a: [4]i32 = [1, 2, ..];
    var s: []i32 = a[0..2];
    var m: mut([]i32) = ^s;
    m[0] = 1;
}
