// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr44937.c
// tags: portable c89
// c-note: volatile on g is dropped. The item-level &g_42 initialiser
// c-note: for g is set inside unsafe in func_45. The goto lbl_13 into
// c-note: the else branch is rewritten: the first loop's init sets
// c-note: p_6 = 0 so its condition is false and its body (which holds
// c-note: the labelled loop) is unreachable except via the goto; only
// c-note: the goto-selected second loop is kept, gated on the original
// c-note: p_6. The discarded bitwise expression in func_45 is sequenced
// c-note: through temps with C precedence ((ptr_cmp) | ((0 == r1) ^ r2)).
var g_19: i32 = 0;
var g_42: ptr i32 = null;
var g: ptr ptr i32 = null;
var g_67: [5][9][2][1]i32 = [[[[0], ..], ..], ..];
fn func_4(p_5: i32, var p_6: c_uchar, p_7: c_uchar) -> i32 {
    var l_8: [1]c_uchar = [0];
    var orig_nonzero: bool = p_6 != 0;
    p_6 = 0;
    if (orig_nonzero) {
        while (p_6 < 1) {
            l_8[p_6 as usize] = 0;
            p_6 = (p_6 + (1 as c_uchar)) as c_uchar;
        }
    }
    return 0;
}
fn func_45(p_46: c_ulong, p_47: c_uchar) -> ptr i32 {
    var l_56: ptr i32 = null;
    var ptr_cmp: bool = false;
    unsafe {
        g = (&g_42) as ptr ptr i32;
        l_56 = (&g_19) as ptr i32;
        ptr_cmp = ((&l_56) as ptr void) != ((&g) as ptr void);
    }
    var gv: c_uchar = 0;
    unsafe {
        gv = g_67[2 as usize][6 as usize][1 as usize][0 as usize] as c_uchar;
    }
    var r1: i32 = func_4(0, gv, 0);
    var r2: i32 = func_4(1, 0, 0);
    var pv: i32 = 0;
    if (ptr_cmp) {
        pv = 1;
    }
    var eqv: i32 = 0;
    if (r1 == 0) {
        eqv = 1;
    }
    var res: i32 = pv | (eqv ^ r2);
    if (res != 0) {
    } else {
    }
    var r: ptr i32 = null;
    return r;
}
