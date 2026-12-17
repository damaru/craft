// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20110126-1.c
// tags: portable c89 gcc-ext
// c-note: __builtin_unreachable becomes a return 1 (that path is
// c-note: unreachable in C). p is a var parameter because the body
// c-note: assigns to it; the int-to-pointer cast is inside unsafe.
fn a(t: ptr i32, var p: ptr const c_char) -> i32 {
    var tv: i32 = 0;
    unsafe {
        tv = *t;
    }
    if (tv == 0) {
    } else if (tv == 1) {
        unsafe {
            p = t as ptr const c_char;
        }
    } else {
        return 1;
    }
    var c0: c_char = 0 as c_char;
    unsafe {
        c0 = p[0];
    }
    if (c0 as i32 != 0) {
        return 0;
    }
    return 1;
}
