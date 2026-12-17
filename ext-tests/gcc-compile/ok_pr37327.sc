// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr37327.c
// tags: portable c89 gcc-ext
// c-note: typedefs fold to c_* types. The tentative globals are
// c-note: never written, so they are const. func_59 is declared
// c-note: variadic in extern "C" as in C. The comma-operator
// c-note: condition in func_26 sequences its calls and discards
// c-note: them; the value is the constant 1. The nested comma
// c-note: expression reduces to its last operand with the inner
// c-note: call sequenced. func_26 has no fallthrough return in C;
// c-note: return 0 is added. Large constants are composed (E313).
const g_2: c_uint = 0;
const g_113: c_uint = 0;
const g_145: c_uint = 0;
extern "C" {
    fn func_93(a: i32) -> i32;
    fn func_59(a: c_uint, ...) -> i32;
    fn func_124(a: c_uint, b: c_long, cval: i32, d: c_uint, e: i32, f: c_uint, g: i32) -> i32;
    fn func_117(a: i32, b: i32, cval: i32, d: i32) -> void;
    fn safe_add_uint64_t_u_u(a: c_uint, b: c_ulonglong) -> i32;
    fn safe_mul_int32_t_s_s(a: i32, b: i32) -> i32;
}
fn safe_add_int8_t_s_s(si1: c_schar, si2: c_short) -> c_uint {
    if ((((si1 as i32) != 0) && ((si2 as i32) != 0) && ((si1 as i32) > (1 - (si2 as i32)))) || (((si1 as i32) != 0) && ((si2 as i32) < 0) && ((si1 as i32) < (-128 - (si2 as i32))))) {
        return si1 as c_uint;
    }
    return ((si1 as i32) + (si2 as i32)) as c_uint;
}
fn func_17(p_18: i32, p_19: c_uint, p_21: c_uint) -> i32 {
    var l_23: c_uint = (0 as c_ulonglong - 1) as c_uint;
    return l_23 as i32;
}
fn func_26(p_27: c_ushort) -> c_uint {
    var l_424: c_uint = 0;
    var c1: i32 = func_93(func_59(safe_add_int8_t_s_s(p_27 as c_schar, 1)));
    var big: c_ulonglong = 52692;
    big = (big * 65536) + 48762;
    big = (big * 65536) + 7038;
    big = (big * 65536) + 17961;
    var c2: i32 = func_124(l_424, -7, 1, g_145, 1, safe_add_int8_t_s_s(1, 1), 1);
    func_117(1, 1, safe_add_uint64_t_u_u(1, big), 1);
    var l_210: c_uint = 0;
    if (func_17(safe_add_int8_t_s_s(g_2 as c_schar, (((1820325946 as i32) | func_17(1, 1, 1)) as c_short)) as i32, 19551, 1) != 0) {
        var l_212: c_uint = 0;
        var sa: c_uint = safe_add_int8_t_s_s(l_210 as c_schar, 1);
        if (safe_mul_int32_t_s_s(1, 1) != 0) {
            var c3: i32 = func_59(1, safe_add_int8_t_s_s(g_113 as c_schar, 1));
        }
        l_212 = 1;
    }
    return 0;
}
