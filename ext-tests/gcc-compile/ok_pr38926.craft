// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr38926.c
// tags: portable c89
// c-note: volatile on g_162 is dropped; the second for update was a
// c-note: bare volatile read, so the loop re-reads g_162 each round.
// c-note: the unsigned comparison g_2 <= -16 is spelled with the
// c-note: wrapped value (0 - 16). Globals are read/written in unsafe.
var g_2: c_uint = 0;
var g_67: c_uint = 0;
var g_162: c_uint = 0;
fn foo(_si1: c_uint) -> i32 {
    if (_si1 != (0 as c_uint)) {
        if (_si1 > (2147483647 as c_uint)) {
            return 1;
        }
    }
    return 0;
}
fn bar(_left: c_uint, _right: i32) -> c_uint {
    var ur: c_uint = _right as c_uint;
    var r: c_uint = if (ur >= (8 as c_uint)) { 1 as c_uint } else { _left >> (_right as c_uint) };
    return r;
}
fn func_62(var p_63: c_uint) -> i32 {
    unsafe {
        p_63 = g_2 & g_67;
    }
    var g2v: c_uint = 0;
    unsafe {
        g2v = g_2;
    }
    if (g2v == (0 as c_uint)) {
        if (p_63 != (0 as c_uint)) {
            return 1;
        }
    }
    unsafe {
        g_67 = bar(p_63, g_2 as i32);
    }
    return 0;
}
fn baz() -> c_uint {
    var g2v: c_uint = 0;
    unsafe {
        g2v = g_2;
    }
    if (g2v != (0 as c_uint)) {
        while (true) {
            var lim: c_uint = (0 as c_uint) - (16 as c_uint);
            unsafe {
                g2v = g_2;
            }
            if (!(g2v <= lim)) {
                break;
            }
            var g162v: c_uint = 0;
            unsafe {
                g162v = g_162;
            }
            while (g162v != (0 as c_uint)) {
                var r1: i32 = func_62(0 as c_uint);
                var r2: i32 = func_62(r1 as c_uint);
                unsafe {
                    g162v = g_162;
                }
            }
            var g67v: c_uint = 0;
            unsafe {
                g67v = g_67;
            }
            if (g67v != (0 as c_uint)) {
                break;
            }
            unsafe {
                g_2 = foo(g_2) as c_uint;
            }
        }
    }
    var rv: c_uint = 0;
    unsafe {
        rv = g_2;
    }
    return rv;
}
