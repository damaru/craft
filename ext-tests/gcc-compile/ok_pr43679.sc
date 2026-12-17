// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr43679.c
// tags: portable c89
// c-note: comma expressions are sequenced (the foo argument is the
// c-note: comma value 0; bar is still called for its side effect, and
// c-note: short-circuiting is kept). The goto lbl_270 out of the loop is
// c-note: rewritten with a stop flag. Item-level &g_23[0] initialisers
// c-note: for g_29 are set inside unsafe in func_37 instead.
extern "C" {
    fn foo(a: c_int, b: c_int) -> c_int;
    fn bar(a: c_int) -> c_int;
}
var g_5: c_uint = 0;
var g_7: i32 = 0;
var g_23: [2]i32 = [0, ..];
var g_29: ptr i32 = null;
var g_59: ptr ptr i32 = null;
var g_186: c_ulong = 0;
fn func_37(p_38: c_long) -> void {
    var l_39: ptr i32 = null;
    unsafe {
        g_29 = (&g_23[0 as usize]) as ptr i32;
        l_39 = (&g_7) as ptr i32;
    }
    var lhs: i32 = 0;
    unsafe {
        lhs = *l_39;
    }
    var rhs_bool: bool = lhs != 0;
    if (!rhs_bool) {
        var ne: bool = false;
        var cmp59: bool = false;
        unsafe {
            ne = *g_29 != *l_39;
            cmp59 = g_59 != ((&l_39) as ptr ptr i32);
        }
        var ba: i32 = 0;
        if (cmp59) {
            ba = 1;
        }
        var bres: c_int = bar(ba as c_int);
        if (bres != 0) {
        } else {
        }
        if (ne) {
        } else {
        }
        var fres: c_int = foo(0, 0);
        rhs_bool = fres != 0;
    }
    var assign_val: i32 = 0;
    if (rhs_bool) {
        assign_val = 1;
    }
    var cur: i32 = 0;
    unsafe {
        *l_39 = assign_val;
        cur = *l_39;
    }
    foo(cur as c_int, 0);
    var l_256: ptr ptr i32 = null;
    unsafe {
        l_256 = (&l_39) as ptr ptr i32;
    }
    var stop: bool = false;
    while (!stop) {
        var cond186: c_ulong = 0;
        unsafe {
            cond186 = g_186;
        }
        if (cond186 == 0) {
            break;
        }
        unsafe {
            *l_256 = *l_256;
        }
        var g5v: c_uint = 0;
        unsafe {
            g5v = g_5;
        }
        if (g5v != 0) {
            stop = true;
        } else {
            unsafe {
                *l_39 = *l_39 & 0;
            }
        }
    }
}
