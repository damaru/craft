// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr36691.c
// tags: portable c89 needs-libc
// c-note: volatile is dropped on the global (no SafeC equivalent
// c-note: needed for check mode). The global unsigned char g_5 is
// c-note: read and written inside unsafe; the subtraction wraps in
// c_uchar as in C. The for loop becomes a while loop that tests
// c-note: g_5 >= 4 before decrementing, as the C loop does.
extern "C" {
    fn abort() -> void;
}
var g_5: c_uchar = 0 as c_uchar;
fn func_1() -> void {
    unsafe {
        g_5 = 9 as c_uchar;
    }
    while (true) {
        var gv: c_uchar = 0 as c_uchar;
        unsafe {
            gv = g_5;
        }
        if (gv < (4 as c_uchar)) {
            break;
        }
        unsafe {
            g_5 = (g_5 - (5 as c_uchar)) as c_uchar;
        }
    }
}
fn main() -> i32 {
    func_1();
    var gv: c_uchar = 0 as c_uchar;
    unsafe {
        gv = g_5;
    }
    if (gv != (0 as c_uchar)) {
        abort();
    }
    return 0;
}
