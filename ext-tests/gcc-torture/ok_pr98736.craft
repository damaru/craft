// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr98736.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the char loop counters b/c are mirrored as i32 locals (and
// c-note: written back to the globals at the end); writes to the a
// c-note: global array are inside unsafe. C falls off main, so an
// c-note: explicit return 0 is added.
var a_g: [6]i32 = [0, ..];
var b_g: c_char = 0 as c_char;
var c_g: c_char = 0 as c_char;
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var darr: [4]i32 = [0, 0, 0, 0];
    var ci: i32 = 0;
    var bv: c_char = 0 as c_char;
    while (ci <= 5) {
        bv = 2 as c_char;
        var bi: i32 = 2;
        while (bi != 0) {
            unsafe {
                a_g[ci] = 8;
            }
            bi -= 1;
            bv = bi as c_char;
        }
        unsafe {
            a_g[ci] = darr[3];
        }
        ci += 1;
    }
    unsafe {
        c_g = ci as c_char;
        b_g = bv;
    }
    var a0: i32 = 0;
    unsafe {
        a0 = a_g[0];
    }
    if (a0 != 0) {
        abort();
    }
    return 0;
}
