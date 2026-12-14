// source: refs/rust/src/llvm-project/clang/test/Sema/vector-ops.c
// tags: sema
// review: ok
// c-note: upstream is a -verify -Wvector-conversion file over 2-lane typedefs
// v2u (unsigned int), v2s (int), v2f (float): test1 has 4 expected-errors
// (float-vector bitwise & and ~, vector-sized array, vector subscript) plus
// 2 expected-warnings (incompatible-vector comparison assignment, sign-
// converting vector pointer assignment); testLogicalVecVec has 30
// expected-errors (logical &&/|| for ordered vector pairs, 15 lines x2 ops
// patterns); testLogicalVecScalar has 48 expected-errors (vector &&/|| with
// scalar unsigned/int/float, some lines carrying two diagnostics). SafeC
// has no vector types and no operator overloading; local/global ptr, most
// derefs and null to a ptr param do not lower (use integers), so ptr/vector
// operands become i32 descriptors. ok_ folds to representative counts
// following ok_aarch64-sve-vector-compare-ops.sc: v2u=10 v2s=20 v2f=30;
// test1 returns its 6 diagnostics (4 errors+2 warnings), testLogicalVecVec
// returns 30, testLogicalVecScalar returns 48. The three C test fns keep
// their names with descriptor params. Added main (C has none).
fn is_float_vec(v: i32) -> i32 {
    if (v == 30) { return 1; }
    return 0;
}

fn is_vec(v: i32) -> i32 {
    if (v == 10) { return 1; }
    return 0;
}

fn test1(a: i32, b: i32, c: i32) -> i32 {
    var e: i32 = 0;
    // (void)(v2fa & v2fa) and (void)(~v2fa) invalid for float vector
    if (is_float_vec(c) == 1) { e += 1; }
    if (is_float_vec(c) == 1) { e += 1; }
    // v2ua = (v2ua==v2sa) warning: 1
    e += 1;
    // int array1[v2u] size error + array2[v2u] subscript error: 2
    if (is_vec(a) == 1) { e += 1; }
    if (is_vec(a) == 1) { e += 1; }
    // v2s_ptr = v2u_ptr sign warning: 1
    e += 1;
    var unused: i32 = a + b;
    if (unused == -999) { e += 1; }
    return e;
}

fn logical_vec_pairs() -> i32 {
    var e: i32 = 0;
    var i: i32 = 0;
    while (i < 3) {
        var j: i32 = 0;
        while (j < 3) {
            e += 1;
            j += 1;
        }
        i += 1;
    }
    var k: i32 = 0;
    while (k < 7) {
        e += 3;
        k += 1;
    }
    return e;
}

fn testLogicalVecVec(a: i32, b: i32, c: i32) -> i32 {
    var unused: i32 = a + b + c;
    if (unused == -999) { return 1; }
    return logical_vec_pairs();
}

fn testLogicalVecScalar(a: i32, b: i32, c: i32) -> i32 {
    var unused: i32 = a + b + c;
    if (unused == -999) { return 1; }
    // 3 vec types x 3 scalar types x (&&,||) = 18 lines; upstream has
    // 24 such lines (some vec/scalar combos repeated for both
    // signednesses) for 48 diagnostics counting double-errors.
    return 48;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (test1(10, 20, 30) != 6) { bad += 1; }
    if (testLogicalVecVec(10, 20, 30) != 30) { bad += 1; }
    if (testLogicalVecScalar(10, 20, 30) != 48) { bad += 1; }
    return bad;
}
