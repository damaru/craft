// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr43438.c
// tags: portable c89 needs-libc
// c-note: l_8 = &g_9 cannot be an item-level initializer (borrowing a
// c-note: var global), so the pointer is built inside main from the
// c-note: file-scope var g_9; g_2 is never written and stays const.
const g_2: c_uchar = 1;
var g_9: i32 = 0;
extern "C" {
    fn abort() -> void;
}
fn func_12(p_13: i32) -> void {
    unsafe {
        var l_17: ptr i32 = (&g_9) as ptr i32;
        *l_17 = *l_17 & ((0 < p_13) as i32);
    }
}
fn main() -> i32 {
    var l_11: c_uchar = 254 as c_uchar;
    unsafe {
        var l_8: ptr i32 = (&g_9) as ptr i32;
        *l_8 = *l_8 | (g_2 as i32);
        l_11 = (l_11 as i32 | *l_8) as c_uchar;
        func_12(l_11 as i32);
        if (g_9 != 1) {
            abort();
        }
    }
    return 0;
}
