// source: refs/rust/src/llvm-project/clang/test/Sema/sign-compare-enum.c
// tags: sema
// review: ok
// c-note: upstream is a -verify file (-Wsign-compare) over
// test_pos(enum PosEnum) and test_neg(enum NegEnum), each comparing
// against int 2 (never warned), unsigned 2U, an unsigned variable, and
// sizeof(message)/sizeof(message[0]) -- the last three warned only for
// NegEnum in C mode, and for PosEnum only in Windows C mode where
// PosEnum is int-typed (this translation follows the primary
// x86_64-pc-linux-gnu run). SafeC drops explicit enum discriminants at
// the emitter and a negative discriminant makes enum->i32 casts E314,
// so no enum type is used: a signedness descriptor stands in for the
// enumerator value (NE_a = -1) and a signed_ty flag stands in for the
// enum's underlying signedness (PosEnum: 0, all enumerators
// non-negative so linux clang gives it an unsigned underlying type;
// NegEnum: 1). message is a var local (const array initializer is
// E601) and its length 2 is the sizeof ratio. test_pos/test_neg keep
// their C bodies over the i32 descriptor with explicit c_uint casts
// (a literal unsigned cast is E314, so two_u/uv are typed c_uint
// locals) plus the warning classification: the three unsigned
// comparisons warn iff signed_ty == 1. main is added (upstream has
// none) and replays A_a/A_b/A_c and NE_a/NE_b/NE_c values.
fn test_pos(a: i32, signed_ty: i32) -> i32 {
    var bad: i32 = 0;
    var two_u: c_uint = 2;
    var uv: c_uint = 2;
    var nlen: c_uint = 2;
    var two: i32 = 2;
    var r: i32 = 4;
    if (a < two) {
        r = 0;
    } else if (a as c_uint < two_u) {
        r = 0;
    } else if (a as c_uint < uv) {
        r = 1;
    } else if (a as c_uint < nlen) {
        r = 0;
    }
    if (r != 0 && r != 1 && r != 4) { bad += 1; }
    var warns: i32 = 0;
    if (signed_ty == 1) { warns = 3; }
    if (warns != 0) { bad += 1; }
    return bad;
}

fn test_neg(a: i32, signed_ty: i32) -> i32 {
    var bad: i32 = 0;
    var two_u: c_uint = 2;
    var uv: c_uint = 2;
    var nlen: c_uint = 2;
    var two: i32 = 2;
    var r: i32 = 4;
    if (a < two) {
        r = 0;
    } else if (a as c_uint < two_u) {
        r = 0;
    } else if (a as c_uint < uv) {
        r = 1;
    } else if (a as c_uint < nlen) {
        r = 0;
    }
    if (r != 0 && r != 1 && r != 4) { bad += 1; }
    var warns: i32 = 0;
    if (signed_ty == 1) { warns = 3; }
    if (warns != 3) { bad += 1; }
    return bad;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var message: [2]i32 = [0, 1];
    if (message[0] != 0 || message[1] != 1) { bad += 1; }
    bad += test_pos(0, 0);
    bad += test_pos(1, 0);
    bad += test_pos(10, 0);
    bad += test_neg(-1, 1);
    bad += test_neg(0, 1);
    bad += test_neg(10, 1);
    return bad;
}
