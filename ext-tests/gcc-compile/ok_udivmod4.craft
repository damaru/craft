// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/udivmod4.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: printf/abort via cinclude stdio.h/stdlib.h; random() and
// c-note: __udivmoddi4 (declared in C with no prototype, its call
// c-note: concretized here) are extern "C". The do-while becomes a
// c-note: while loop with an explicit break test, and the infinite
// c-note: for(;;i++) becomes a while loop with i stepped by hand
// c-note: (including on the continue path). Shift amounts are cast
// c-note: to the left operand type.
use io = cinclude("stdio.h");
use st = cinclude("stdlib.h");
extern "C" {
    fn random() -> c_long;
    fn __udivmoddi4(n: c_ulonglong, d: c_ulonglong, rp: ptr c_ulonglong) -> c_ulonglong;
}
fn xlrandom() -> c_longlong {
    var x: c_longlong = 0;
    var a: c_uint = 0;
    var bits: i32 = 64;
    var b: c_uint = 0;
    while (true) {
        a = random() as c_uint;
        b = (a & (15 as c_uint)) + (1 as c_uint);
        x = x << (b as c_longlong);
        a = (a >> 18) & (1 as c_uint);
        if (a != (0 as c_uint)) {
            x = x | ((((1 as i32) << (b as i32)) - 1) as c_longlong);
        }
        bits -= (b as i32);
        if (bits < 0) {
            break;
        }
    }
    return x;
}
fn main() -> i32 {
    var n: c_ulonglong = 0;
    var d: c_ulonglong = 0;
    var q: c_ulonglong = 0;
    var r: c_ulonglong = 0;
    var rr: c_ulonglong = 0;
    var i: i32 = 0;
    while (true) {
        n = xlrandom() as c_ulonglong;
        d = xlrandom() as c_ulonglong;
        if (d == (0 as c_ulonglong)) {
            i += 1;
            continue;
        }
        q = __udivmoddi4(n, d, (&r) as ptr c_ulonglong);
        if ((i % 1000000) == 0) {
            io.printf("Testing udivmoddi4: %d iterations made\n", i as c_int);
        }
        rr = n - (q * d);
        if ((rr != r) || (r >= d)) {
            io.printf("Testing udivmoddi4: failure after %d iterations\n", i as c_int);
            io.printf("n=%lX%08lX\n", (n >> 32) as c_uint, n as c_uint);
            io.printf("d=%lX%08lX\n", (d >> 32) as c_uint, d as c_uint);
            io.printf("q=%lX%08lX\n", (q >> 32) as c_uint, q as c_uint);
            io.printf("r=%lX%08lX\n", (r >> 32) as c_uint, r as c_uint);
            io.printf("rr=%lX%08lX\n", (rr >> 32) as c_uint, rr as c_uint);
            st.abort();
        }
        i += 1;
    }
    return 0;
}
