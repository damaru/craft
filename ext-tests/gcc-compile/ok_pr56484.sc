// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr56484.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_memset becomes memset via cinclude string.h
// c-note: (the builtin is incidental). The bar prototype becomes
// c-note: an extern "C" declaration. The a < 0 ternary becomes an
// c-note: if. The pointer to the global b array is built and cast
// c-note: inside unsafe.
var b: [4096]c_uchar = [0, ..];
extern "C" {
    fn bar() -> i32;
}
use sm = cinclude("string.h");
fn foo() -> i32 {
    var a: i32 = 0;
    while (bar() != 0) {
        var c: i32 = bar();
        if (a < 0) {
        } else {
            a = c;
        }
        var bp: ptr c_uchar = null;
        var dp: ptr void = null;
        unsafe {
            bp = (&b[0]) as ptr c_uchar;
            dp = bp as ptr void;
        }
        sm.memset(dp, 0, sizeof([4096]c_uchar));
    }
    return a;
}
