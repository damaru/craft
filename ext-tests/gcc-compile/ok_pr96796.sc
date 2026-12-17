// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr96796.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the dg gnu17/-fpermissive/-fcommon options are
// c-note: dropped. The signed 8-bit bit-field f0 becomes a
// c-note: plain c_schar (no sizeof/layout is observed). The
// c-note: bodiless mismatched func_50 prototype is dropped
// c-note: (E116); the entry call in func_1, whose argument
// c-note: types do not match the definition in the C source,
// c-note: is adapted positionally (f3 as the int, a zero S0
// c-note: for the int argument, a zero S1 for the int). The
// c-note: self-referential initialiser of the unused l_1350
// c-note: is zeroed; the uninitialised l_985_1 is zero. The
// c-note: use of the uninitialised l_1422 in its own
// c-note: initialiser is approximated with the value 0 (it is
// c-note: an uninitialised read in C); the chained assignment
// c-note: to f0 and the int-to-pointer assignments are
// c-note: sequenced inside unsafe. __builtin_printf becomes
// c-note: printf, its format argument formed by casting the
// c-note: integer to a pointer inside unsafe. The missing
// c-note: C returns become return 0 / return null.
use io = cinclude("stdio.h");
struct S0_s {
    f0: c_schar,
    f1: c_uint,
    f4: c_uint
}
struct S1_s {
    f3: c_long,
    f4: c_char
}
var g_3_4: S1_s = S1_s { f3: 0 as c_long, f4: 0 as c_char };
var g_5: i32 = 0;
var func_1_l_32: i32 = 0;
var func_50___trans_tmp_31: i32 = 0;
var g_144: S0_s = S0_s { f0: 0 as c_schar, f1: 0 as c_uint, f4: 0 as c_uint };
var g_834: S0_s = S0_s { f0: 0 as c_schar, f1: 0 as c_uint, f4: 0 as c_uint };
var g_1255: S0_s = S0_s { f0: 0 as c_schar, f1: 0 as c_uint, f4: 0 as c_uint };
var g_1261: S0_s = S0_s { f0: 0 as c_schar, f1: 0 as c_uint, f4: 0 as c_uint };
var g_273: [120]i32 = [0, ..];
var g_555: ptr i32 = null;
var g_979: ptr ptr c_char = null;
var g_1092_0: i32 = 0;
var g_1193: i32 = 0;
extern "C" {
    fn safe_div_func_int64_t_s_s(p: ptr i32) -> void;
    fn safe_mod_func_uint32_t_u_u(v: S0_s) -> void;
}
fn safe_mul_func_int16_t_s_s(si1: i32, si2: i32) -> i32 {
    return si1 * si2;
}
fn func_1() -> i32 {
    var g34v: S1_s = S1_s { f3: 0 as c_long, f4: 0 as c_char };
    var z0: S0_s = S0_s { f0: 0 as c_schar, f1: 0 as c_uint, f4: 0 as c_uint };
    var z1: S1_s = S1_s { f3: 0 as c_long, f4: 0 as c_char };
    unsafe {
        g34v = g_3_4;
    }
    func_50(g34v.f3 as i32, z0, z1, 8, 3);
    return 0;
}
fn func_50(p_51: i32, p_52: S0_s, var p_53: S1_s, p_54: i32, p_55: i32) -> ptr S0_s {
    var __trans_tmp_30: i32 = 0;
    var __trans_tmp_22: c_char = 0 as c_char;
    var __trans_tmp_19: c_short = 0 as c_short;
    var l_985_1: c_long = 0 as c_long;
    var l_1191: [8]c_long = [0 as c_long, ..];
    unsafe {
        safe_div_func_int64_t_s_s((&g_273[0]) as ptr i32);
        var fmtv: c_ulonglong = g_1261.f4 as c_ulonglong;
        io.printf(fmtv as ptr const c_char);
        safe_mod_func_uint32_t_u_u(g_834);
        g_144.f0 = ((g_144.f0 as i32) + 1) as c_schar;
        while (true) {
            var l_1350: S1_s = S1_s { f3: 0 as c_long, f4: 0 as c_char };
            while (p_53.f3 != (0 as c_long)) {
                while (g_1193 <= 2) {
                    var idxv: c_long = l_985_1 + p_53.f3;
                    **g_979 = 10 as c_char;
                    var mularg2: i32 = p_55 % ((**g_979) as i32);
                    __trans_tmp_19 = safe_mul_func_int16_t_s_s(l_1191[idxv as usize] as i32, mularg2) as c_short;
                    __trans_tmp_22 = (g_1255.f1 * (p_53.f4 as c_uint)) as c_char;
                    __trans_tmp_30 = (__trans_tmp_19 as i32) + (__trans_tmp_22 as i32);
                    if (__trans_tmp_30 != 0) {
                        g_1261.f0 = p_51 as c_schar;
                    } else {
                        g_1255.f0 = p_53.f3 as c_schar;
                        var lv: i32 = 0;
                        var step1: bool = lv > 0;
                        var step2: bool = (step1 as i32) < 0;
                        var step3: bool = g_144.f4 != (step2 as c_uint);
                        var rhs: i32 = (step3 as i32) ^ 51;
                        g_834.f0 = rhs as c_schar;
                        var l_1422: ptr i32 = (rhs as c_ulonglong) as ptr i32;
                        g_555 = (((0 - 1) as c_ulonglong) as ptr i32);
                        g_1092_0 = g_1092_0 | func_50___trans_tmp_31;
                    }
                    g_1193 += 1;
                }
                p_53.f3 = p_53.f3 - (1 as c_long);
            }
        }
        return null;
    }
}
