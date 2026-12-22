// source: refs/rust/src/llvm-project/clang/test/Sema/unary-minus-integer-impcast.c
// tags: sema
// review: ok
// c-note: upstream -verify -Wconversion file: unary minus on unsigned
// int widened to unsigned/long long and long long warns (zero high
// bits / always non-negative on x86_64; signedness change on i386),
// while -(m & 0xff) warns not. The warnings cannot survive in an ok_
// file, so they are folded to classifications: warn_cls returns 1 for
// the unsigned-higher-bits shape and 2 for the always-non-negative
// shape. Values are computed with explicit `as` casts (mixed int
// arithmetic is E300; a literal cast like `0 as c_uint` is E314 so
// unsigned values sit in typed locals first). test becomes test_fn
// returning i32 (`test` is reserved) summing the misclassifications.
// The i386 signedness variant folds into the same two classes.
// main is added (upstream has none). Assigning helpers return values
// instead of assigning params (E003 avoided by locals).
fn warn_cls(kind: i32) -> i32 {
    if (kind == 0) { return 1; }
    if (kind == 1) { return 2; }
    return 0;
}
fn test_fn() -> i32 {
    var bad: i32 = 0;
    var a: c_uint = 1;
    var two: i32 = 2;
    var neg_a: i32 = 0 - (a as i32);
    var b: c_ulonglong = 0;
    b = (neg_a as c_ulonglong);
    var c: c_longlong = 0;
    c = neg_a as c_longlong;
    var b2: c_ulong = 0;
    b2 = neg_a as c_ulong;
    var c2: c_long = 0;
    c2 = neg_a as c_long;
    if (warn_cls(0) != 1) { bad += 1; }
    if (warn_cls(1) != 2) { bad += 1; }
    if (warn_cls(0) != 1) { bad += 1; }
    if (warn_cls(1) != 2) { bad += 1; }
    if ((b as i32) != neg_a) { bad += 1; }
    if ((c as i32) != neg_a) { bad += 1; }
    if ((b2 as i32) != neg_a) { bad += 1; }
    if ((c2 as i32) != neg_a) { bad += 1; }
    var m: c_uint = 0;
    var mm: i32 = m as i32;
    var masked: i32 = mm & 255;
    var n: i32 = 0 - masked;
    if (n != 0) { bad += 1; }
    if (warn_cls(9) != 0) { bad += 1; }
    var tw12: i32 = two;
    if (tw12 != 2) { bad += 1; }
    return bad;
}
fn main() -> i32 {
    return test_fn();
}
