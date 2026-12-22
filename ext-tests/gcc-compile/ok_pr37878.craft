// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr37878.c
// tags: portable c89
// c-note: the integer-to-pointer cast chain and the double-pointer
// c-note: cast are inside unsafe. The identical second cast/deref
// c-note: is pure, so it reuses the computed pointer. y and z are
// c-note: var globals written inside unsafe.
var y: f64 = 0.0;
var z: f64 = 0.0;
fn foo(x: c_long) -> void {
    var dp: ptr f64 = null;
    unsafe {
        var lp: ptr c_long = (x - 1) as ptr c_long;
        var lp2: ptr c_long = lp + (1 as usize);
        dp = lp2 as ptr f64;
    }
    unsafe { y = *dp; }
    unsafe { z = *dp; }
}
