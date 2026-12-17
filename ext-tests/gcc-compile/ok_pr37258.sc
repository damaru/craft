// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr37258.c
// tags: portable c89 gcc-ext
// c-note: the int*_t/uint*_t typedefs fold to the c_* types. The
// c-note: tentative globals are never written in this file, so they
// c-note: are const. lshift_u_s and func_77 have no fallthrough
// c-note: return in C; a return is added. The for(p=0;0;p+=1) loops
// c-note: never execute and fold to the assignment. The large LL
// c-note: constant is composed from 16-bit chunks (E313).
const g_230: c_uint = 0;
const g_294: c_schar = 0;
const g_316: c_ushort = 0;
const g_334: c_uint = 0;
const g_375: i32 = 0;
const g_380: c_longlong = 0;
extern "C" {
    fn func_99(p_100: c_short, p_101: i32, p_102: i32, p_103: i32, p_105: c_longlong, p_106: i32, p_107: i32, p_108: c_short, p_109: c_short) -> i32;
    fn mod_rhs(x: c_longlong) -> i32;
    fn lshift_s_s(a: i32, b: i32) -> i32;
    fn func_112(a: c_long, b: c_uint) -> i32;
    fn func_23(a: i32, b: i32) -> void;
    fn func_82(a: i32, b: i32, cval: c_longlong, d: i32, e: c_short, f: i32, g: i32) -> c_long;
}
fn lshift_u_s(left: c_uint, right: i32) -> c_uint {
    var maxv: c_uint = (0 as c_ulonglong - 1) as c_uint;
    var rshift: c_uint = maxv >> (right as c_uint);
    if ((right != 0) || ((right as c_uint) >= (32 as c_uint)) || (left > rshift)) {
        return left;
    }
    return left;
}
fn div_rhs(rhs: c_long) -> c_ulong {
    if (rhs == 0) {
        return 1;
    }
    return rhs as c_ulong;
}
fn func_77(var p_79: c_longlong) -> i32 {
    var l_397: c_short = 0;
    if (mod_rhs(p_79) != 0) {
        p_79 = 1;
    } else {
        p_79 = 0;
    }
    if (lshift_s_s(1, func_112(2, lshift_u_s(g_334, p_79 as i32))) != 0) {
        var l_384: c_schar = 0;
        var l_414: c_longlong = 0;
        if (lshift_u_s(g_375 as c_uint, 1) != 0) {
            func_23(func_99(1, 1, 1, 1, g_230 as c_longlong, p_79 as i32, 1, g_334 as c_short, 1), 1);
            p_79 = 0;
        }
        if (div_rhs(func_82(1, 1, g_380, 1, l_397, 1, 1)) != (0 as c_ulong)) {
            var big: c_ulonglong = 64418;
            big = (big * 65536) + 23715;
            big = (big * 65536) + 33448;
            big = (big * 65536) + 51828;
            func_99(func_82(1, g_334 as i32, g_294 as c_longlong, func_112(1, (p_79 & 1) as c_uint), g_316 as c_short, 1, 1) as c_short, 1, (big as c_longlong) as i32, l_384 as i32, l_414, 0, 1, 1, 1);
        }
    }
    return 0;
}
