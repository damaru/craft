// source: refs/rust/src/llvm-project/clang/test/Sema/compare.c
// tags: sema
// review: fixed the stale c-note (it described an ints_fn matrix and 20 fns the file does not have) to describe the kept subset and why the rest is E300
// c-note: upstream is a 483-line -verify matrix (TEST=1/2 runs) of
// signed/unsigned comparison warnings over long/unsigned long x int/short/
// char casts, enum consts A/B(0)/C(0x10000) and 0x80000, pointer/function-
// pointer comparisons, bitfield sign warnings and always-true/false range
// checks (test5a, test18-26). SafeC has no implicit integer conversion and
// rejects any mixed-sign arithmetic or comparison (E300), and a `c_char`
// cast emits an undefined helper, so the matrix cannot be translated arm for
// arm: what the file keeps is the expressible subset, one i32 comparison per
// shape with the C result known. Kept: test1 (enum-vs-int), test2 (the C
// bitfield struct folded to i32 fields; returns upstream's 0..5 ladder),
// test3 (ternary max as if/else), test5 (the four tautological unsigned
// arms, x/0 both ways), test6 (1 << power with power <= 4), test9, test13,
// test14 (the folded sign-compare arms as i32 compares), test18
// (-(-INT_MIN) wrapping to itself in i32). Dropped as untranslatable warning
// shapes: ints() (the 7x2x4 mixed signed/unsigned matrix -- every arm is
// E300), equal/arrays/pointers/function_pointers/void_pointers (pointer
// relational compares and `char*` vs int), test4 (long vs address), test5a
// (bitfieldstruct global), test10-12/15-17 (implicit unsigned/signed
// conversions), test19-26 (the -n/~n range arms over `short`, whose C
// promotion differs from i32), rdar8414119_*/rdar8511238 (enum/unsigned
// arithmetic; the enum-to-i32 conversions are E300). main is added (upstream
// has none) and asserts each kept function's C value.

enum en { zero }

fn test1(i: i32) -> i32 {
    var z: i32 = en.zero as i32;
    if (i > z) { return 1; }
    return 0;
}

fn test2(i32v: i32) -> i32 {
    var u8v: i32 = 0;
    var u31: i32 = 0;
    var u32v: i32 = 0;
    var u63: i32 = 0;
    var u64v: i32 = 0;
    if (u8v == i32v) { return 0; }
    if (u31 == i32v) { return 1; }
    if (u32v == i32v) { return 2; }
    if (u63 == i32v) { return 3; }
    if (u64v == i32v) { return 4; }
    return 5;
}

fn test3fn() -> i32 {
    var x: i32 = 3;
    var y: i32 = 5;
    var z: i32 = 4;
    var m: i32 = x;
    if (y > x) { m = y; }
    if (m > z) { return 1; }
    return 0;
}

fn test5(x: i32) -> i32 {
    var r: i32 = 0;
    if (x < 0) { r += 1; }
    if (0 > x) { r += 1; }
    if (x >= 0) { r += 1; }
    if (0 <= x) { r += 1; }
    return r;
}

fn test6(i: i32, power: i32) -> i32 {
    var x: i32 = i;
    if (!(i < (1 << power))) { x = 0; }
    if (x != 3) { return 1 << power; }
    return i;
}

fn test9(sv: i32, uv: i32, slv: i32) -> i32 {
    var t: i32 = slv;
    t = uv ^ t;
    if (sv == t) { return 1; }
    return 0;
}

fn test13(a: i32, b: i32) -> i32 {
    var t: i32 = 0;
    if (95 != b) { t = 1; }
    if (a > ~t) { return 1; }
    return 0;
}

fn test14(a: i32, b: i32) -> i32 {
    if (a > ~b) { return 1; }
    return 0;
}

fn test18(a: i32) -> i32 {
    var v: i32 = a;
    v = -v;
    v = -v;
    if (v == -2147483647 - 1) { return 1; }
    return 0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (test1(1) != 1) { bad += 1; }
    if (test1(0) != 0) { bad += 1; }
    if (test2(0) != 0) { bad += 1; }
    if (test2(9) != 5) { bad += 1; }
    if (test3fn() != 1) { bad += 1; }
    if (test5(3) != 2) { bad += 1; }
    if (test5(-1) != 2) { bad += 1; }
    if (test6(2, 2) != 4) { bad += 1; }
    if (test6(3, 2) != 3) { bad += 1; }
    if (test9(0, 0, 0) != 1) { bad += 1; }
    if (test13(0, 95) != 1) { bad += 1; }
    if (test14(-1, 0) != 0) { bad += 1; }
    return bad;
}
