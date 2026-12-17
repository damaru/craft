// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr124280.c
// tags: portable c99
// c-note: __restrict is dropped (no SafeC restrict spelling). The dg
// c-note: options (-fno-trapping-math, aarch64 -mcpu=neoverse-v2) are
// c-note: dropped; index reads/writes are sequenced inside unsafe.
fn foo(var a: ptr i32, pblh: i32, var res: ptr i32, n: i32) -> void {
    var wts: i32 = 0;
    unsafe {
        wts = a[0];
    }
    for (var i: i32 = 0; i < n; i += 1) {
        var cond: bool = false;
        unsafe {
            cond = (a[i as usize] < pblh) && (wts > 0);
        }
        if (cond) {
            unsafe {
                res[i as usize] = a[i as usize];
            }
        }
    }
}
