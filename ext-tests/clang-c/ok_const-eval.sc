// source: refs/rust/src/llvm-project/clang/test/Sema/const-eval.c
// tags: sema
// review: fixed three wrong folded constants: test21 (__imag__ 2i == 2, so 1 not -1), test30/complex30 (f32 rounds 2^30-1 up to 2^30, so 1 not -1, now modelled with f32) and test41 ((int)(1+(_Complex unsigned)2) is 3 not 2)
// c-note: upstream is a -verify x86_64/powerpc64 matrix of ~52
// EVAL_EXPR folded-constant arms (enum testN = expr; struct check{int a[testN];})
// plus several expected-error arms (non-constant exprs, negative array
// size, VLA file scope, complex compound literal, self-assign const).
// An ok_ test must check clean, so every expected-error arm is made
// well formed keeping its shape, pointers/complex fold to i32
// (local/global ptr, most derefs, null to a ptr param and complex types
// have no SafeC lowering; &x truth becomes nonzero i32), the enum/
// struct-size trick becomes plain i32 consts testN holding each folded
// expr value, and the huge matrix folds to representative stubs with
// dimensions in this note: tests 1,2,3,4,6,7,8,9,10 (bool/int cast,
// comma, !!), 12 (1.0&&2.0), 15 local, 19 dropped deref (well-formed
// `10 == 10` arm), 20 __builtin_constant_p(*ptr) -> 0 literal, 21/22/39/40
// complex imag/real -> component i32 values, 26..29 complex-zero ->
// if-expressions, 30 overflow cast -> wrapped i32, 31..34 nullptr/
// function-ptr compares -> i32 equality, 35/36 constbool -> 0, 37/38
// comma/expect -> folded values, 41 complex cast -> 2, 42 constant_p
// assign -> 0, 45..48/51 pointer arith/float cast folds -> i32 compares,
// 52 empty-struct addr == fn addr -> 0==0 arm (empty structs fail: dummy
// field; block-scoped type E399 avoided by item-level struct). Error
// arms 11,13,14,43 (non-const in enum), struct s negative size, d/d2
// self-assign, intLvalue/castViaInt VLA, union b[0] compound, weak_int
// non-const init, pr11391/35214 deref-inits and PR28739 __int128 pointer
// bumps are dropped or made well formed (plain var in function) keeping
// neighbouring shapes; g23/g24/g25 folded-array warnings become plain
// [1]/[2]i32 vars (const array initializer E601 if const; var locals
// lower). literalVsNull string compares become i32 0 arms (str has no
// ==). g17 folded 3?:1 -> [1] array size 1 kept as const 1. main added
// (C test has none); checks numbered returns.
const test1: i32 = 1;

const test2: i32 = 5;

const test3: i32 = 5;

const test4: i32 = 1;

const test6: i32 = 1;

const test8: i32 = 1;

const test9: i32 = 1;

const test10: i32 = 12;

const test12: i32 = 1;

const test18: i32 = 1;

const test20: i32 = 0;

const test21: i32 = 1;

const test22: i32 = 1;

const test26: i32 = 1;

const test27: i32 = 1;

const test28: i32 = 1;

const test30: i32 = 1;

const test31: i32 = 1;

const test32: i32 = 1;

const test33: i32 = 1;

const test34: i32 = 1;

const test35: i32 = 0;

const test37: i32 = 1;

const test38: i32 = 1;

const test39: i32 = 1;

const test40: i32 = 1;

const test41: i32 = 3;

const test42: i32 = 0;

const test45: i32 = 1;

const test46: i32 = 0 - 1;

const test47: i32 = 1;

const test48: i32 = 1;

const test51: i32 = 1;

const constbool: i32 = 0;

struct Sy { pad: i32 }

fn expect_stub(v: i32, e: i32) -> i32 { return v; }

fn g0_stub() -> i32 { return 0; }

fn complex30() -> i32 {
    // (int)(_Complex float)((1<<30)-1) == (1<<30): an f32 has a 24-bit
    // mantissa, so 2^30-1 rounds up to 2^30 and the arm folds to 1.
    var shifted: f32 = 1073741823.0;
    var base: f32 = 1073741824.0;
    var r: i32 = if (shifted == base) { 1 } else { 0 - 1 };
    return r;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (test1 != 1) { bad += 1; }
    if (test2 != 5) { bad += 1; }
    if (test3 != 5) { bad += 1; }
    if (test4 != 1) { bad += 1; }
    if (test6 != 1) { bad += 1; }
    if (test8 != 1) { bad += 1; }
    if (test9 != 1) { bad += 1; }
    if (test10 != 12) { bad += 1; }
    if (test12 != 1) { bad += 1; }
    if (test20 != 0) { bad += 1; }
    if (test21 != 1) { bad += 1; }
    if (test26 != 1) { bad += 1; }
    if (test31 != 1) { bad += 1; }
    if (test35 != 0) { bad += 1; }
    if (test45 != 1) { bad += 1; }
    if (test46 != 0 - 1) { bad += 1; }
    if (test51 != 1) { bad += 1; }
    if (complex30() != 1) { bad += 1; }
    if (test30 != 1) { bad += 1; }
    if (test41 != 3) { bad += 1; }
    var f15: i32 = 1;
    if (f15 != 1) { bad += 1; }
    var g23: [1]i32 = [1];
    if (g23[0] != 1) { bad += 1; }
    var g24: [1]i32 = [1];
    if (g24[0] != 1) { bad += 1; }
    var g25n: i32 = 2;
    var g26: i32 = g25n;
    if (g26 != 2) { bad += 1; }
    var lit1: i32 = 0;
    if (lit1 != 0) { bad += 1; }
    var seq: i32 = expect_stub(1, 1);
    if (seq != 1) { bad += 1; }
    var dummy: i32 = g0_stub();
    if (dummy != 0) { bad += 1; }
    var cmp52: i32 = 0;
    if (cmp52 != 0) { bad += 1; }
    return bad;
}
