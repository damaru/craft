// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr44030.c
// tags: portable c89
// c-note: the item-level &g_4 initializer for g_54 is set inside unsafe
// c-note: in func. The goto lbl_110 back into the first for loop is
// c-note: rewritten as an outer again-loop (the labelled loop's init
// c-note: sets g_4 = 0, so its empty body never runs on entry).
type int32_t = i32;
type uint32_t = c_uint;
fn safe_sub_func_uint32_t_u_u(ui1: uint32_t, ui2: uint32_t) -> uint32_t {
    return ui1 - ui2;
}
var l_105: [7]i32 = [0, ..];
var g_4: int32_t = 0;
var g_54: ptr int32_t = null;
fn func(p_73: int32_t, p_74: ptr int32_t, var p_75: int32_t, p_76: ptr ptr int32_t, p_77: ptr ptr int32_t) -> ptr int32_t {
    unsafe {
        g_54 = (&g_4) as ptr int32_t;
    }
    var again: bool = true;
    while (again) {
        again = false;
        unsafe {
            g_4 = 0;
        }
        var first_cond: i32 = 0;
        unsafe {
            first_cond = g_4;
        }
        if (first_cond != 0) {
            unsafe {
                g_4 = 1;
            }
            again = true;
        }
        p_75 = -28;
        while (p_75 != 0) {
            var gv: i32 = 0;
            unsafe {
                gv = g_4;
            }
            if (gv != 0) {
                again = true;
                break;
            }
            unsafe {
                *g_54 = 0;
            }
            p_75 = safe_sub_func_uint32_t_u_u(p_75 as uint32_t, 1) as i32;
        }
    }
    var res: ptr int32_t = null;
    unsafe {
        res = (&l_105[5 as usize]) as ptr int32_t;
    }
    return res;
}
