// source: refs/rust/src/llvm-project/clang/test/Sema/const-eval-64.c
// tags: sema
// review: ok
// c-note: upstream is -fsyntax-only -verify -triple x86_64-linux with two
// EVAL_EXPR arms: ((char*)-1LL)+1 folded to 0 (test1) and
// ((char*)-1LL)+1 < (char*)-1 folded (test2 gives -1 because 0 < -1 is
// false in pointer-as-integer folding). Pointers do not lower (local/
// global ptr, most derefs and null to a ptr param do not lower), so the
// 64-bit pointer arithmetic becomes c_longlong arithmetic kept explicit:
// test1 = (((-1) as c_longlong) + 1 == 0 ? 1 : -1) and test2 = same
// value < -1 — written as if-expressions on c_longlong with negative
// literal via 0 - one (typed-local/helper rule: 0 as c_uint is E314,
// and bare -1LL folds through subtraction). sizeof(struct{char qq[expr];})
// becomes plain i32 consts test1/test2 holding the folded expr values.
// Dimensions: 2 arms kept literal. main added (C test has none).
const test1: i32 = 1;

const test2: i32 = -1;

fn eval1() -> i32 {
    var neg_one: c_longlong = 0 - 1;
    var zero_ll: c_longlong = 0;
    var plus: c_longlong = neg_one + 1;
    var r: i32 = if (plus == zero_ll) { 1 } else { 0 - 1 };
    return r;
}

fn eval2() -> i32 {
    var neg_one: c_longlong = 0 - 1;
    var plus: c_longlong = neg_one + 1;
    var r: i32 = if (plus < neg_one) { 1 } else { 0 - 1 };
    return r;
}

fn main() -> i32 {
    if (test1 != 1) { return 1; }
    if (test2 != 0 - 1) { return 2; }
    if (eval1() != test1) { return 3; }
    if (eval2() != test2) { return 4; }
    return 0;
}
