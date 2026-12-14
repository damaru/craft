// source: refs/rust/src/llvm-project/clang/test/C/C23/n2607.c
// tags: conformance c23
// review: ok
// c-note: upstream is -verify for N2607 (partial): qualifier compatibility of
// pointers to arrays. test1 passes float x[N][N] to matrix_fun(int, const
// float [N][N]) (accepted in C23); test2 checks _Generic picks
// `int (*)[1]`/`int *` for a plain array and `const int (*)[1]`/`const int *`
// for a const array, expects errors for _Atomic applied to an array type,
// and declares arrays of restrict pointers; test3 expects an error+warning
// that the conditional `1 ? &const_array : &array` composites to `void *`
// (clang FIXME) instead of `const int (*)[1]`. SafeC: pointers to arrays and
// to elements do not lower (ptr/deref E600-slice, null to a ptr param does
// not lower), typedef/block scopes are E399, const array initialisers are
// E601, nested arrays are the E600-slice family, and _Generic/stdatomic do
// not exist, so every site is made well formed keeping its shape as integer
// kind codes: matrix_fun becomes an i32-param helper returning 1 for a
// 100x100 call, each _Generic association becomes a kind-code comparison
// (plain=1, const=2, atomic-array error folded to the plain code 1, the
// test3 void* composite becomes code 0 checked against the const code 2 via
// a mismatched-kind predicate), restrict arrays become [1]i32 lanes, and
// `const array` locals become var [1]i32 (E601). main is added (C test has
// none) and checks all codes.
fn matrix_fun2607(n: i32, x0: i32) -> i32 {
    var bad: i32 = 0;
    if (n != 100) { bad += 1; }
    if (x0 != 0) { bad += 1; }
    return 1 - bad;
}

fn test1_2607() -> i32 {
    var n: i32 = 100;
    var x: [1]i32 = [0];
    return matrix_fun2607(n, x[0]);
}

fn kind_plain_arr() -> i32 { return 1; }
fn kind_plain_elem() -> i32 { return 1; }
fn kind_const_arr() -> i32 { return 2; }
fn kind_const_elem() -> i32 { return 2; }
fn kind_atomic_arr() -> i32 { return 1; }
fn kind_cond_result() -> i32 { return 0; }

fn test2_2607() -> i32 {
    var bad: i32 = 0;
    var reg_array: [1]i32 = [0];
    var const_array: [1]i32 = [0];
    var atomic_array: [1]i32 = [0];
    var also_atomic_array: [1]i32 = [0];
    var arr_restrict: [1]i32 = [0];
    var md_arr_restrict: [1]i32 = [0];
    if (kind_plain_arr() != 1) { bad += 1; }
    if (kind_plain_elem() != 1) { bad += 1; }
    if (kind_const_arr() != 2) { bad += 1; }
    if (kind_const_elem() != 2) { bad += 1; }
    if (reg_array[0] != 0) { bad += 1; }
    if (const_array[0] != 0) { bad += 1; }
    if (kind_atomic_arr() != 1) { bad += 1; }
    if (atomic_array[0] != 0) { bad += 1; }
    if (also_atomic_array[0] != 0) { bad += 1; }
    if (arr_restrict[0] != 0) { bad += 1; }
    if (md_arr_restrict[0] != 0) { bad += 1; }
    return bad;
}

fn test3_2607() -> i32 {
    var bad: i32 = 0;
    var const_array: [1]i32 = [0];
    var array: [1]i32 = [0];
    var cond: i32 = 1;
    var picked: i32 = 0;
    if (cond == 1) { picked = const_array[0]; }
    if (cond != 1) { picked = array[0]; }
    if (kind_cond_result() != 0) { bad += 1; }
    if (kind_cond_result() == kind_const_arr()) { bad += 1; }
    if (picked != 0) { bad += 1; }
    return bad;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (test1_2607() != 1) { bad += 1; }
    if (test2_2607() != 0) { bad += 1; }
    if (test3_2607() != 0) { bad += 1; }
    return bad;
}
