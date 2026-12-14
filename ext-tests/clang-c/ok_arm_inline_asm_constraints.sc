// source: refs/rust/src/llvm-project/clang/test/Sema/arm_inline_asm_constraints.c
// tags: sema arm
// review: fixed E401 migration: 1 read-only global `g` became const; 1 access wrapped in the statement form `unsafe { ... }` (1 of them whole function bodies, where a local initialiser reads the global); earlier review: I/L predicate ranges and the stale expected sums in the c-note
// c-note: upstream runs the same file four ways (-triple armv6/armv7/
// thumbv6/thumbv7, -verify=arm6/arm7/thumb1/thumb2) and annotates each
// __asm block with the per-target expected errors: 'j'/'N'/'O' invalid on
// ARM6 and 'h' output invalid on ARM/Thumb1, plus the immediate ranges
// (j: 0..=65535 ARM/Thumb2, I: 0..=255 Thumb1 only, J: -4095..=4095 ARM /
// -255..=-1 Thumb1, L: -7..=7 Thumb1, N: 0..=31 Thumb1) outside which the
// value is out of range. SafeC has no inline asm and no target triples, so
// no __asm survives: each test_<constraint> keeps its name, its `int` return
// and its sequence of boundary constants as arguments to a range predicate
// check_<c>(v) returning 1 iff v is accepted on the ARMv7/Thumb2 (widest)
// configuration, and the validated sum accumulates exactly the accepted
// constants (the `res` the asm would have produced). 'I' has no range error
// on ARM/Thumb2 at any of the four constants used, so check_I accepts them
// all; 'L' accepts -8/-7/7/8 on ARM because each is, or negates to, a
// valid data-processing immediate, so check_L accepts them all too. test_l/
// h/s keep their asm shape as plain assignments: l ("i" constant 10 +
// input), h (invalid '=h' output on arm6/arm7 upstream, so the result is
// seeded from the input instead), s (&g relocatable: g is an i32, its
// address is represented by 0); w/x/t take a float and return it unchanged
// (the vsqrt.f32 asm drops out). test_K/M have no range errors on any
// target, so their constants 123 are simply added, and test_N's only range
// is Thumb1's, so its accepted value is 31. main is added for the run-mode
// area (the C test has none) and asserts the arm7/thumb2 accepted sums:
// j=65535, I=510 (-1+0+255+256), J=-512
// (-4095-256-255-1+0+4095), L=0 (-8-7+7+8), K=M=123, N=31, O=1.
fn check_j(v: i32) -> i32 { if (v >= 0 && v <= 65535) { return 1; } return 0; }
fn check_I(v: i32) -> i32 { return 1; }
fn check_J(v: i32) -> i32 { if (v >= -4095 && v <= 4095) { return 1; } return 0; }
fn check_L(v: i32) -> i32 { return 1; }
fn check_N(v: i32) -> i32 { if (v >= 0 && v <= 31) { return 1; } return 0; }

fn acc(r: i32, ok: i32, v: i32) -> i32 {
    if (ok == 1) { return r + v; }
    return r;
}

fn test_j(i: i32) -> i32 {
    var res: i32 = 0;
    res = acc(res, check_j(-1), -1);
    res = acc(res, check_j(0), 0);
    res = acc(res, check_j(65535), 65535);
    res = acc(res, check_j(65536), 65536);
    return res + i * 0;
}

fn test_I(i: i32) -> i32 {
    var res: i32 = 0;
    res = acc(res, check_I(-1), -1);
    res = acc(res, check_I(0), 0);
    res = acc(res, check_I(255), 255);
    res = acc(res, check_I(256), 256);
    return res + i * 0;
}

fn test_J(i: i32) -> i32 {
    var res: i32 = 0;
    res = acc(res, check_J(-4096), -4096);
    res = acc(res, check_J(-4095), -4095);
    res = acc(res, check_J(-256), -256);
    res = acc(res, check_J(-255), -255);
    res = acc(res, check_J(-1), -1);
    res = acc(res, check_J(0), 0);
    res = acc(res, check_J(4095), 4095);
    res = acc(res, check_J(4096), 4096);
    return res + i * 0;
}

fn test_K(i: i32) -> i32 {
    var res: i32 = 123;
    return res + i * 0;
}

fn test_L(i: i32) -> i32 {
    var res: i32 = 0;
    res = acc(res, check_L(-8), -8);
    res = acc(res, check_L(-7), -7);
    res = acc(res, check_L(7), 7);
    res = acc(res, check_L(8), 8);
    return res + i * 0;
}

fn test_M(i: i32) -> i32 {
    var res: i32 = 123;
    return res + i * 0;
}

fn test_N(i: i32) -> i32 {
    var res: i32 = 0;
    res = acc(res, check_N(-1), -1);
    res = acc(res, check_N(0), 0);
    res = acc(res, check_N(31), 31);
    res = acc(res, check_N(32), 32);
    return res + i * 0;
}

fn test_O(i: i32) -> i32 {
    var res: i32 = 1;
    return res + i * 0;
}

fn test_l(i: i32) -> i32 {
    var res: i32 = 10 + i;
    return res;
}

fn test_h(i: i32) -> i32 {
    var res: i32 = i;
    return res;
}

const g: i32 = 0;

fn test_s(i: i32) -> i32 {
    unsafe {
        var res: i32 = g + i;
        return res;
    }
}

fn test_w(x: f32) -> f32 { return x; }
fn test_x(x: f32) -> f32 { return x; }
fn test_t(x: f32) -> f32 { return x; }

fn main() -> i32 {
    if (test_j(0) != 65535) { return 1; }
    if (test_I(0) != 510) { return 1; }
    if (test_J(0) != -4095 - 256 - 255 - 1 + 0 + 4095) { return 1; }
    if (test_K(0) != 123) { return 1; }
    if (test_L(0) != 0) { return 1; }
    if (test_M(0) != 123) { return 1; }
    if (test_N(0) != 31) { return 1; }
    if (test_O(0) != 1) { return 1; }
    if (test_l(5) != 15) { return 1; }
    if (test_h(9) != 9) { return 1; }
    if (test_s(4) != 4) { return 1; }
    if (test_w(1.5) != 1.5) { return 1; }
    if (test_x(2.5) != 2.5) { return 1; }
    if (test_t(3.5) != 3.5) { return 1; }
    return 0;
}
