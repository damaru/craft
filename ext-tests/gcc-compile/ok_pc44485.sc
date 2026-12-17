// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pc44485.c
// tags: portable c89 gcc-ext
// c-note: the GNU omitted-middle ?: in foo becomes an if returning
// c-note: 1 (the middle operand is the condition itself). func_21
// c-note: is defined before int324 and its prototype is dropped
// c-note: (forward declarations are E116/E201). The calls in
// c-note: int324 sequence the g_4 read, the &g_4 argument and the
// c-note: typed null fourth argument inside unsafe; the g_54.f1
// c-note: loop is rewritten with unsafe reads and writes. In
// c-note: func_21 the two goto loops between lbl_29 and lbl_28 are
// c-note: kept inside unsafe (check mode); the (unsigned short) foo
// c-note: cast goes through &foo, ptr void and usize. l_53 is
// c-note: zero-initialised (the C local is uninitialised).
struct S0 {
    f1: c_ushort
}
var g_4: i32 = 0;
var g_54: S0 = S0 { f1: 3428 };
fn foo(si1: i32, si2: i32) -> i32 {
    var cond: bool = ((si1 > 0) && (si2 > 0) && (si1 > -si2)) || ((si1 < 0) && (si2 < 0) && (si1 < -si2));
    if (cond) {
        return 1;
    }
    return si1 + si2;
}
fn func_21(p_22: ptr i32, int32p_24: ptr i32, var p_25: c_uint, p_26: ptr const i32) -> i32 {
    unsafe {
        for (p_25 = 0 as c_uint; true; p_25 += 1 as c_uint) {
        lbl_29:
            if (p_25 != (0 as c_uint)) {
                goto lbl_28;
            }
        }
    lbl_28:
        for (p_25 = 0 as c_uint; p_25 < (9 as c_uint); p_25 += 1 as c_uint) {
            if (p_25 != (0 as c_uint)) {
                goto lbl_29;
            }
        }
        var l_53: c_ushort = 0;
        while (l_53 != (0 as c_ushort)) {
            l_53 = ((((&foo) as ptr void) as usize) as i32) as c_ushort;
        }
    }
    return 0;
}
fn int324(p_15: c_uint, p_16: ptr i32, p_17: ptr i32, p_18: ptr i32) -> void {
    var cond: i32 = 0;
    unsafe {
        var g4v: i32 = g_4;
        var g4p: ptr i32 = (&g_4) as ptr i32;
        var nullp: ptr const i32 = null;
        var rn: i32 = func_21(p_18, g4p, 0 as c_uint, nullp);
        cond = foo(g4v, rn);
    }
    if (cond != 0) {
        while (true) {
            var fv: c_ushort = 0;
            unsafe {
                fv = g_54.f1;
            }
            if (fv == (0 as c_ushort)) {
                break;
            }
            unsafe {
                g_54.f1 = ((fv as i32) + 1) as c_ushort;
            }
        }
    }
}
