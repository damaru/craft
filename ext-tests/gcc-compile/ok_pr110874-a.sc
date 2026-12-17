// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr110874-a.c
// tags: portable c89
// c-note: 0x1FAE99D5L does not fit i32 (E313), so it is composed in u32
// c-note: from 16-bit chunks and cast to i32. Struct tag gets _s suffix.
struct S1_s { f0: c_uint }
var g_161: i32 = 0;
fn func_109(var g_227: c_uint, t: c_uint) -> void {
    var l_178: S1_s = S1_s { f0: 0 };
    var tmp: u32 = (6574 as u32 * 65536 as u32) + (39381 as u32);
    var l_160: i32 = tmp as i32;
    var l_230: [1]ptr i32 = [(&l_160) as ptr i32];
    if (l_160 != 0) {
        var neg: i32 = 0 - 7;
        l_178.f0 = neg as c_uint;
        while (l_178.f0 != 0) {
            g_227 += 1;
            break;
        }
        unsafe {
            g_161 = g_227 as i32;
        }
    }
    unsafe {
        g_161 = ((g_161 as c_uint) & t) as i32;
    }
}
