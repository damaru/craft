// source: refs/rust/src/llvm-project/clang/test/C/C23/n2683_2.c
// tags: conformance c23
// review: ok
// c-note: upstream is FileCheck over LLVM IR for N2683 checked arithmetic
// (the codegen companion to n2683.c): three void functions each alloca a
// result+bool flag and call ckd_add(&i64,INT32_MAX,1), ckd_sub(&i32,
// INT32_MAX,-1), ckd_mul(&i32,3,2). SafeC has no ckd_* builtins and no
// ptr-to-result lowering (ptr/deref E600-slice; null to a ptr param does
// not lower) and bool locals do not lower (i32 0/1), so each becomes a
// value helper returning {res, flagged} computed on typed locals (mixed
// int arithmetic is E300, literal casts are E314): the add is done in i64
// (2147483647+1=2147483648, no overflow), the sub is the i32 INT32_MAX-(-1)
// overflow case (flag set, wrapped result -2147483648 kept), the mul is
// the normal 3*2=6 case (flag clear). The LLVM IR shape (alloca/store/
// sadd.with.overflow) has no SafeC equivalent and is dropped. main is
// added (C test has none) and checks all three {result,flag} pairs.
struct Ckd2Res64 { res: i64, flagged: i32 }
struct Ckd2Res32 { res: i32, flagged: i32 }

fn ckd_add_overflow_to64() -> Ckd2Res64 {
    var result64: i64 = 0;
    var a: i64 = 2147483647;
    var b: i64 = 1;
    var r: i64 = a + b;
    var flagged: i32 = 0;
    if (r < a) { flagged = 1; }
    result64 = r;
    var out: Ckd2Res64 = Ckd2Res64 { res: result64, flagged: flagged };
    return out;
}

fn ckd_sub_overflow() -> Ckd2Res32 {
    var result32: i32 = 0;
    var a: i32 = 2147483647;
    var b: i32 = 0 - 1;
    var r: i32 = a - b;
    var flagged: i32 = 0;
    if (r < a) { flagged = 1; }
    result32 = r;
    var out: Ckd2Res32 = Ckd2Res32 { res: result32, flagged: flagged };
    return out;
}

fn ckd_mul_normal() -> Ckd2Res32 {
    var a: i32 = 3;
    var result: i32 = 0;
    var b: i32 = 2;
    var r: i32 = a * b;
    var flagged: i32 = 0;
    if (a != 0) {
        var q: i32 = r / a;
        if (q != b) { flagged = 1; }
    }
    result = r;
    var out: Ckd2Res32 = Ckd2Res32 { res: result, flagged: flagged };
    return out;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var t1: Ckd2Res64 = ckd_add_overflow_to64();
    if (t1.flagged != 0) { bad += 1; }
    if (t1.res != 2147483648) { bad += 1; }
    var t2: Ckd2Res32 = ckd_sub_overflow();
    if (t2.flagged != 1) { bad += 1; }
    if (t2.res != 0 - 2147483647 - 1) { bad += 1; }
    var t3: Ckd2Res32 = ckd_mul_normal();
    if (t3.flagged != 0) { bad += 1; }
    if (t3.res != 6) { bad += 1; }
    return bad;
}
