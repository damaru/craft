// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr71295.c
// tags: portable c89
// c-note: fn2 is an extern C declaration because forward prototypes are
// c-note: rejected as definitions. The global loop counter a and the
// c-note: array b are used inside unsafe; the uninitialised b is
// c-note: zero-initialised.
extern "C" {
    fn fn2(x: c_longlong) -> void;
}
var a: i32 = 0;
fn fn1() -> void {
    unsafe {
        var b: [3]c_longlong = [0, ..];
        a = 0;
        while (a < 3) {
            b[a as usize] = 1 as c_longlong;
            a = a + 1;
        }
        fn2(b[1]);
    }
}
