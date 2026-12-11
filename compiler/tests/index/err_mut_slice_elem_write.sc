// expect: E300 line 10
// q: Q77
// `^` over a slice view yields the exclusive view type `^[]i32` (slice_mut), so
// annotating the binding as `mut([]i32)` is a type mismatch. The old
// `mut`-of-shared-slice form is therefore unreachable from source, and a
// writable element view is `^a[0..2]` (see ok_slice_mut_write.sc).
fn f() -> void {
    var a: [4]i32 = [1, 2, ..];
    var s: []i32 = a[0..2];
    var m: mut([]i32) = ^s;
    m[0] = 1;
}
