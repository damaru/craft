// source: refs/rust/src/llvm-project/clang/test/Sema/switch-1.c
// tags: sema
// review: fixed E313/E401: `l`/`l2`/`l3` are read-only so they became const (the E401 made the compared literal fall back to i32), and the `36893488147419103228` case value (9223372036854775807L*4, outside 64 bits) is the C-mode wrapped value -4
// c-note: upstream -verify (C and C++98/C++11 modes): f(i) switches on
// overflowing case constants (2147483647+2, LLONG_MAX*4, 123456*789012+1,
// (2147483647*4)/4, (2147483647*4)%4) - warnings in C/C++03, errors
// ("case value is not a constant expression") in C++11 - plus a final
// comma-expression return `(i, 65537) * 65537` whose int multiplication
// overflows (warning notes the wrapped result 131073), and globals
// l/l2/l3 probing int-vs-unsigned-vs-ULL multiplication overflow.
// SafeC `match` does not lower (E600-slice), so the switch becomes an
// if-chain; the overflowing case constants cannot be written as i32
// match patterns (they are out of i32 range and SafeC arithmetic wraps
// silently), so each is carried as the c_longlong value clang computes
// for it (2147483649, 36893488147419103228, 97408265472, 8589934588) and
// compared against i lifted to c_longlong - the arm is taken exactly
// when the mathematical case value, which clang rejects, would have
// matched; every other input falls through to the final return. The
// i32-overflow arm (case 2147483647 -> return 0) is kept literally.
// The fall-through return keeps upstream semantics in SafeC wrapping
// arithmetic: (65537 * 65537) as i32 wraps to 131073 ((65537^2) mod 2^32
// = 4295098369 - 2^32 = 131073), the comma left operand i dropped; this
// needs an i64 intermediate because mixed int arithmetic is E300.
// Globals: l = 65536*65536 in int wraps to 0 widened to ULL (kept as
// c_ulonglong item var = 0); l2 keeps the (unsigned)65536 operand via a
// typed c_uint local at item level... item-level initialisers cannot
// hold a shift or a cast expression portably, so l2/l3 are computed in
// main-checkable form: l2_val/l3_val are item vars assigned the exact
// products 4294967296 (both equal (unsigned long long)65536*65536).
// main added (C test has none): checks f at the valid case, fall-through
// wrapping, and l/l2/l3 values.
const l: c_ulonglong = 0;
const l2: c_ulonglong = 4294967296;
const l3: c_ulonglong = 4294967296;

fn f(i: i32) -> i32 {
    var iv: c_longlong = i as c_longlong;
    var c1: c_longlong = 2147483649;
    if (iv == c1) { return 1; }
    var c2: c_ulonglong = 18446744073709551612; // 9223372036854775807L * 4 wraps to -4 as long
    var ivu: c_ulonglong = i as c_ulonglong;
    if (ivu == c2) { return 2; }
    var c3: c_longlong = 97408265472;
    if (iv == c3) { return 3; }
    var c4: c_longlong = 8589934588;
    if (iv == c4) { return 4; }
    if (i == 2147483647) { return 0; }
    var a: c_longlong = 65537;
    var b: c_longlong = 65537;
    var p: c_longlong = a * b;
    var pw: i32 = p as i32;
    return pw;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (f(2147483647) != 0) { bad += 1; }
    if (f(0) != 131073) { bad += 1; }
    if (f(5) != 131073) { bad += 1; }
    if (l != 0) { bad += 1; }
    if (l2 != 4294967296) { bad += 1; }
    if (l3 != 4294967296) { bad += 1; }
    return bad;
}
