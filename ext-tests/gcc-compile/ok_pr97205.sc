// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr97205.c
// tags: portable c89 gcc-ext
// c-note: __attribute__((aligned(2))) on the typedef is
// c-note: dropped: alignment 2 has no effect on an int type
// c-note: and SafeC has no equivalent spelling here.
type x_s = i32;
var a: i32 = 0;
fn f() -> i32 {
    var b: x_s = 0;
    unsafe {
        b = a;
    }
    return b;
}
