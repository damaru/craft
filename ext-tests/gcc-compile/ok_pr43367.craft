// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr43367.c
// tags: portable c89
// c-note: the comma in the if condition sequences the discarded
// c-note: func_39 call before testing p_48. The nested for loops and
// c-note: goto lbl_59 are kept inside unsafe (check mode), wrapped in
// c-note: an outer loop so the goto restarts the second loop as in C.
// c-note: Uninitialised locals are zero-initialised.
var g_17: c_uchar = 0;
fn func_39(p_40: c_uchar, p_41: ptr c_uchar) -> c_uchar {
    return 0;
}
fn int327(p_48: c_uchar, var p_49: c_uchar) -> void {
    var l_52: c_uint = 0;
    var l_58: [2]c_uchar = [0, 0];
    var i: i32 = 0;
    var j: i32 = 0;
    var p49p: ptr c_uchar = (&p_49) as ptr c_uchar;
    func_39(l_52 as c_uchar, p49p);
    if (p_48 != (0 as c_uchar)) {
        var l_60: ptr c_uchar = null;
        var l: ptr c_uchar = null;
        unsafe {
            l = (&l_58[1 as usize]) as ptr c_uchar;
            while (true) {
                while (j != 0) {
                lbl_59:
                    break;
                }
                l = null;
                p_49 = 1 as c_uchar;
                while (p_49 != (0 as c_uchar)) {
                    var l_61: [1][6]ptr ptr c_uchar = [[null, null, null, null, null, null]];
                    var k: i32 = 0;
                    while (k < 1) {
                        l_61[i as usize][k as usize] = (&l_60) as ptr ptr c_uchar;
                        k += 1;
                    }
                    goto lbl_59;
                }
            }
        }
    }
}
