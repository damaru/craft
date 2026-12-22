// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr37305.c
// tags: portable c89 gcc-ext
// c-note: __INT_MAX__ folds to 2147483647. safe_add_s_s and func_24
// c-note: have no fallthrough return in C; return 0 is added. g_8 is
// c-note: never written, so it is const; -1L for a uint32 is built
// c-note: as (0-1) in a wider type (E313).
const g_8: c_uint = 0;
extern "C" {
    fn safe_mod_u_u(a: c_uint, b: c_uint) -> i32;
}
fn safe_add_s_s(si1: i32, si2: i32) -> i32 {
    if (((si1 > 0) && (si2 > 0) && (si1 > si2)) || ((si1 < 0) && (si2 < 0) && (si1 < ((0 - 2147483647 - 1) - si2)))) {
        return si1;
    }
    return 0;
}
fn func_24(p_25: i32) -> c_uint {
    var l_30: c_uint = (0 as c_ulonglong - 1) as c_uint;
    if ((safe_mod_u_u(1, 1) | safe_add_s_s(g_8 as i32, l_30 as i32)) != 0) {
        return 1;
    }
    return 0;
}
