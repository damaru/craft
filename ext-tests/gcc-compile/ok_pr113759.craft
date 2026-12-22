// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr113759.c
// tags: portable c89 gcc-ext
// c-note: extern short t[] has no extern-data form (TI-43); it is a
// c-note: defined var global placeholder. The __builtin_unreachable
// c-note: guards (b >= 0, c > 0 assumptions) are dropped; d is
// c-note: zero-initialised (C leaves it uninitialised if the loop
// c-note: runs zero times).
var t: [1]c_short = [0];
fn foo(var cp: i32, b: i32) -> i32 {
    var d: i32 = 0;
    while (cp >= 0) {
        var aa: i32 = b + cp;
        unsafe {
            d = t[(aa as usize)] as i32;
            t[(aa as usize)] = 0;
        }
        cp -= 1;
    }
    return d;
}
