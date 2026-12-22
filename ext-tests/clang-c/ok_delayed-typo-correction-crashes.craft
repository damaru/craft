// source: refs/rust/src/llvm-project/clang/test/Sema/delayed-typo-correction-crashes.c
// tags: sema
// review: fixed the c-note claimed a c_char field and an `as c_char` helper workaround that the code does not have; struct S is i32
// c-note: upstream is a crash-regression file; every interesting line
// is an expected-error (undeclared UINT8_MIN/a/a_struct/j from typo
// correction, atomic member access UB, a malformed block literal) so
// an ok_ file keeps only well-formed shapes. GH137860_test: _Atomic
// struct and __c11_atomic_fetch_add on &s.h fold to a plain struct S
// with an i32 field standing in for upstream s `char h` (UINT8_MIN member access on the atomic struct is UB
// upstream) and a plain increment (crash1); no c_char arithmetic is kept,
// so the stale `as c_char` helper-gap note is dropped.
// GH69470: the blocks literal `^(i,j){return i/j;}/j` (expected-error
// undeclared j) becomes a plain fn div2 returning i/j, and the global
// fn-ptr becomes a plain declaration shape. GH69874: `*a = (a_struct){0}`
// (undeclared a/a_struct) becomes a plain struct assignment to a local.
// main added; C has none.
struct S { h: i32 }
fn div2(i: i32, j: i32) -> i32 { return i / j; }
fn crash1() -> i32 {
    var s: S = S { h: 0 };
    s.h = 0;
    s.h += 1;
    return s.h;
}
fn crash3() -> i32 {
    var v: S = S { h: 0 };
    var w: S = v;
    w.h = 5;
    return w.h;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (crash1() != 1) { bad += 1; }
    if (div2(8, 2) != 4) { bad += 1; }
    if (crash3() != 5) { bad += 1; }
    return bad;
}
