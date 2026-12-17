// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/align-2.c
// tags: portable c89 needs-libc
// c-note: struct c_double is a prelude name (E209), renamed c_double_s;
// c-note: long double fields become f64 (no SafeC spelling); the globals
// c-note: are var (float fields in an item-level const aggregate fail
// c-note: E603) and are read inside unsafe in main (E401).
struct a_short { c: c_char, s: c_short }
struct a_int { c: c_char, i: i32 }
struct b_int { s: c_short, i: i32 }
struct a_float { c: c_char, f: f32 }
struct b_float { s: c_short, f: f32 }
struct a_double { c: c_char, d: f64 }
struct b_double { s: c_short, d: f64 }
struct c_double_s { i: i32, d: f64 }
struct d_double { f: f32, d: f64 }
struct a_ldouble { c: c_char, ld: f64 }
struct b_ldouble { s: c_short, ld: f64 }
struct c_ldouble { i: i32, ld: f64 }
struct d_ldouble { f: f32, ld: f64 }
struct e_ldouble { d: f64, ld: f64 }
var s_c_s: a_short = a_short { c: 'a' as c_char, s: 13 };
var s_c_i: a_int = a_int { c: 'b' as c_char, i: 14 };
var s_s_i: b_int = b_int { s: 15, i: 16 };
var s_c_f: a_float = a_float { c: 'c' as c_char, f: 17.0 };
var s_s_f: b_float = b_float { s: 18, f: 19.0 };
var s_c_d: a_double = a_double { c: 'd' as c_char, d: 20.0 };
var s_s_d: b_double = b_double { s: 21, d: 22.0 };
var s_i_d: c_double_s = c_double_s { i: 23, d: 24.0 };
var s_f_d: d_double = d_double { f: 25.0, d: 26.0 };
var s_c_ld: a_ldouble = a_ldouble { c: 'e' as c_char, ld: 27.0 };
var s_s_ld: b_ldouble = b_ldouble { s: 28, ld: 29.0 };
var s_i_ld: c_ldouble = c_ldouble { i: 30, ld: 31.0 };
var s_f_ld: d_ldouble = d_ldouble { f: 32.0, ld: 33.0 };
var s_d_ld: e_ldouble = e_ldouble { d: 34.0, ld: 35.0 };
extern "C" {
    fn abort() diverges;
}
fn main() -> i32 {
    unsafe {
        if (s_c_s.c != ('a' as c_char)) { abort(); }
        if (s_c_s.s != 13) { abort(); }
        if (s_c_i.c != ('b' as c_char)) { abort(); }
        if (s_c_i.i != 14) { abort(); }
        if (s_s_i.s != 15) { abort(); }
        if (s_s_i.i != 16) { abort(); }
        if (s_c_f.c != ('c' as c_char)) { abort(); }
        if (s_c_f.f != 17.0) { abort(); }
        if (s_s_f.s != 18) { abort(); }
        if (s_s_f.f != 19.0) { abort(); }
        if (s_c_d.c != ('d' as c_char)) { abort(); }
        if (s_c_d.d != 20.0) { abort(); }
        if (s_s_d.s != 21) { abort(); }
        if (s_s_d.d != 22.0) { abort(); }
        if (s_i_d.i != 23) { abort(); }
        if (s_i_d.d != 24.0) { abort(); }
        if (s_f_d.f != 25.0) { abort(); }
        if (s_f_d.d != 26.0) { abort(); }
        if (s_c_ld.c != ('e' as c_char)) { abort(); }
        if (s_c_ld.ld != 27.0) { abort(); }
        if (s_s_ld.s != 28) { abort(); }
        if (s_s_ld.ld != 29.0) { abort(); }
        if (s_i_ld.i != 30) { abort(); }
        if (s_i_ld.ld != 31.0) { abort(); }
        if (s_f_ld.f != 32.0) { abort(); }
        if (s_f_ld.ld != 33.0) { abort(); }
        if (s_d_ld.d != 34.0) { abort(); }
        if (s_d_ld.ld != 35.0) { abort(); }
    }
    return 0;
}
