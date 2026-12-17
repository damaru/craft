// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr44687.c
// tags: portable c89
// c-note: definitions are ordered before use and the forward
// c-note: declaration of func_72 is dropped (SafeC has no forward
// c-note: declarations). The goto lbl_94 backward jump becomes a loop.
// c-note: The item-level &g_18[0][3][0][0] initialiser for g_17 is set
// c-note: inside unsafe in func_72. l_95 = {-1L} is 255 as c_uchar.
type int32_t = i32;
type uint8_t = c_uchar;
struct S0 {
    f0: uint8_t
}
var g_18: [7][5][1][1]ptr S0 = [[[[null], ..], ..], ..];
var g_17: ptr ptr S0 = null;
var g_86: int32_t = 0;
fn func_72(p_73: uint8_t, p_74: S0) -> S0 {
    var l_85: ptr int32_t = null;
    unsafe {
        g_17 = (&g_18[0 as usize][3 as usize][0 as usize][0 as usize]) as ptr ptr S0;
        l_85 = (&g_86) as ptr int32_t;
    }
    var done72: bool = false;
    while (!done72) {
        var v: i32 = 0;
        unsafe {
            v = *l_85;
        }
        if (v != 0) {
            unsafe {
                *l_85 = *l_85 ^ 0;
            }
        }
        var gv: i32 = 0;
        unsafe {
            gv = g_86;
        }
        if (gv == 0) {
            done72 = true;
        }
    }
    var res: S0 = S0 { f0: 0 };
    unsafe {
        res = **g_17;
    }
    return res;
}
fn int326(p_67: ptr ptr S0, p_68: int32_t, p_69: ptr ptr int32_t, p_70: ptr S0) -> void {
    var l_95: S0 = S0 { f0: 255 };
    var inner: S0 = func_72(0, l_95);
    func_72(1, inner);
}
