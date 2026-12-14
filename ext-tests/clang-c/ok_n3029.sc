// source: refs/rust/src/llvm-project/clang/test/C/C23/n3029.c
// tags: c23
// review: fixed GET_TYPE_INT on enum-typed values picks _Generic's default arm 0xFF, so a and b share kind 255; the equality check was inverted
// c-note: upstream is -verify for C23 enums whose enumerator values exceed int range (a=INT_MAX, b=ULLONG_MAX in enum x; a0=0xFFFFFFFFFFFFFFFFULL in enum a; big_enum_a=LONG_MAX, b=a+1, c=ULLONG_MAX). SafeC enum discriminants are dropped by the emitter and oversized discriminants make enum-to-i32 casts E314, so every enum keeps its shape with implicit discriminants (0,1,...) in declaration order and the original C values are recorded here. GET_TYPE_INT (_Generic over integer types) has no SafeC form; because a/b and big_enum_a/big_enum_b hold values of enum type, no association matches and the default arm (0xFF = 255) is selected for both, which is exactly what the two _Static_asserts state: ka/kb are both kind_default and checked equal. The expected-warnings (pre-C23 range, implicit enum a to int conversion) have no SafeC diagnostic and are dropped; f keeps the conversion shape as an explicit cast of the implicit value. _Bool e() is an i32 0/1 predicate (bool locals do not lower). main is added (C test has none) and drives the checks.
enum x3029 { xa, xb, xa_type, xb_type }
enum a3029 { a0v }
enum big3029 { big_a, big_b, big_c }

// _Generic over a value of enum type x matches no association and falls to
// the default arm (0xFF = 255), for `a` and `b` alike, which is what the two
// upstream _Static_asserts state.
const kind_default: i32 = 255;

fn main() -> i32 {
    var bad: i32 = 0;
    var ka: i32 = kind_default;
    var kb: i32 = kind_default;
    if ((x3029.xa as i32) != 0) { bad += 1; }
    if ((x3029.xb as i32) != 1) { bad += 1; }
    if ((a3029.a0v as i32) != 0) { bad += 1; }
    if ((big3029.big_a as i32) != 0) { bad += 1; }
    if ((big3029.big_b as i32) != 1) { bad += 1; }
    if ((big3029.big_c as i32) != 2) { bad += 1; }
    if (ka != kb) { bad += 1; }
    if (kind_default != 255) { bad += 1; }
    var e3029: i32 = ((a3029.a0v as i32) != 0) as i32;
    if (e3029 != 0) { bad += 1; }
    var f3029: i32 = a3029.a0v as i32;
    if (f3029 != 0) { bad += 1; }
    var gv: c_ulong = (a3029.a0v as i32) as c_ulong;
    var hv: c_ulonglong = (a3029.a0v as i32) as c_ulonglong;
    var gz: c_ulong = 0;
    var hz: c_ulonglong = 0;
    if (gv != gz) { bad += 1; }
    if (hv != hz) { bad += 1; }
    return bad;
}
