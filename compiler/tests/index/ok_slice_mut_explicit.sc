// xfail: ^[]T elaborates to mut(slice) instead of slice_mut, so an explicit exclusive slice type cannot be named
// q: Q139
fn f() -> void {
    var a: [4]i32 = [1, 2, ..];
    const e: ^[]i32 = ^a[0..2];
}
