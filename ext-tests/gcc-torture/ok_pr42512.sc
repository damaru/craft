// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr42512.c
// tags: portable c89 needs-libc
// c-note: the for update (unsigned char)(l_2 - 1) is sequenced as
// c-note: the last statement of a while(true) body (the C condition
// c-note: l_2 != 0 is the loop-head break test). g_3 |= l_2 is
// c-note: computed in i32 and cast back to c_short; global
// c-note: read/write is in unsafe.
extern "C" {
    fn abort() -> void;
}
var g_3: c_short = 0;
fn main() -> i32 {
    var l_2: i32 = 0 - 1;
    while (true) {
        if (l_2 == 0) {
            break;
        }
        unsafe {
            var gv: i32 = (g_3 as i32) | l_2;
            g_3 = gv as c_short;
        }
        l_2 = ((l_2 - 1) as c_uchar) as i32;
    }
    var gv2: i32 = 0;
    unsafe {
        gv2 = g_3 as i32;
    }
    if (gv2 != 0 - 1) {
        abort();
    }
    return 0;
}
