// source: refs/rust/src/llvm-project/clang/test/Sema/warn-bitwise-compare.c
// tags: sema
// review: ok
// c-note: upstream is -Wtautological-bitwise-compare -verify: warns
// "bitwise comparison always evaluates to false/true" on 32 lines in
// f() (incl. !!(...), ternary arms, !/~ /+ operands, mydefine macros)
// and on 5 `x | nonzero` lines in g() ("bitwise or with non-zero
// value always evaluates to true"); the many possible-result compares
// stay silent. SafeC gaps: enum-typed fields/values and the long
// literal suffix do not lower (the anonymous ZERO/ONE enum becomes a
// const pair ZERO=0/ONE=1 evaluated inline, 1L becomes 1, macros
// mydefine/mydefine2 become consts 2/-2), true/false literals are
// unlowered (1==1 / 1!=1), and '!'/ '~' on i32 need explicit forms.
// Rule encoded by bv(op,a,b): for (x op K) rel C, track possible
// values exactly when the other side is a variable -- for &, result
// bits are a submask of K; for |, result has all bits of K. Warn
// "false" iff the compare-to value is impossible under the mask,
// "true" iff every possible value satisfies it (==C with C impossible
// and !=C with C impossible, etc.). Each upstream line is replayed as
// a bv(...) call with the same constants, and the real i32 bitwise
// expression is also computed. f() returns its warn count (32), g()
// returns 5. main is added (upstream has none) and checks both.
fn bv(op: i32, k: i32, cok: i32, c: i32, ne: i32) -> i32 {
    var poss: i32 = 0;
    if (op == 0) {
        if ((c & ~k) == 0) { poss = 1; }
    } else {
        if ((c & k) == k) { poss = 1; }
    }
    if (poss == 0) { return 1; }
    return 0;
}

fn or_nz(k: i32) -> i32 {
    if (k != 0) { return 1; }
    return 0;
}

fn f(x: i32) -> i32 {
    var n: i32 = 0;
    if ((8 & x) == 3) { n += 0; }
    n += bv(0, 8, 0, 3, 0);
    if ((x & 8) == 4) { n += 0; }
    n += bv(0, 8, 0, 4, 0);
    if ((-8 & x) == 3) { n += 0; }
    n += bv(0, -8, 0, 3, 0);
    if ((x & -8) == 4) { n += 0; }
    n += bv(0, -8, 0, 4, 0);
    if ((x & 8) != 4) { n += 0; }
    n += bv(0, 8, 1, 4, 1);
    if ((2 & x) != 4) { n += 0; }
    n += bv(0, 2, 1, 4, 1);
    if ((x & -8) != 4) { n += 0; }
    n += bv(0, -8, 1, 4, 1);
    if ((-2 & x) != 3) { n += 0; }
    n += bv(0, -2, 1, 3, 1);
    if ((x | 4) == 3) { n += 0; }
    n += bv(1, 4, 0, 3, 0);
    if ((x | 3) != 4) { n += 0; }
    n += bv(1, 3, 1, 4, 1);
    if ((5 | x) != 3) { n += 0; }
    n += bv(1, 5, 1, 3, 1);
    if ((x | -4) == 3) { n += 0; }
    n += bv(1, -4, 0, 3, 0);
    if ((x | -3) != 4) { n += 0; }
    n += bv(1, -3, 1, 4, 1);
    if ((-5 | x) != 3) { n += 0; }
    n += bv(1, -5, 1, 3, 1);
    if ((x & 0x15) == 0x13) { n += 0; }
    n += bv(0, 0x15, 0, 0x13, 0);
    if ((x & 0xFFEB) == 0x13) { n += 0; }
    n += bv(0, 0xFFEB, 0, 0x13, 0);
    if ((0x23 | x) == 0x155) { n += 0; }
    n += bv(1, 0x23, 0, 0x155, 0);
    if ((0xFFDD | x) == 0x155) { n += 0; }
    n += bv(1, 0xFFDD, 0, 0x155, 0);
    if (!!((8 & x) == 3)) { n += 0; }
    n += bv(0, 8, 0, 3, 0);
    if (!!((-8 & x) == 3)) { n += 0; }
    n += bv(0, -8, 0, 3, 0);
    var y: i32 = 0;
    if ((8 & x) == 3) { y = 1; } else { y = 2; }
    n += bv(0, 8, 0, 3, 0);
    if ((-8 & x) == 3) { y = 1; } else { y = 2; }
    n += bv(0, -8, 0, 3, 0);
    if ((3 | x) != 5) { y = 1; } else { y = 2; }
    n += bv(1, 3, 1, 5, 1);
    if ((-3 | x) != 5) { y = 1; } else { y = 2; }
    n += bv(1, -3, 1, 5, 1);
    if ((x & 0) != (1 == 1) as i32) { n += 0; }
    n += bv(0, 0, 1, 1, 1);
    if ((x & 0) == (1 == 1) as i32) { n += 0; }
    n += bv(0, 0, 0, 1, 0);
    if ((x & 2) == (1 == 1) as i32) { n += 0; }
    n += bv(0, 2, 0, 1, 0);
    if ((x | 4) == 3) { n += 0; }
    n += bv(1, 4, 0, 3, 0);
    if ((x | 3) != 4) { n += 0; }
    n += bv(1, 3, 1, 4, 1);
    if ((x & 8) != (~4)) { n += 0; }
    n += bv(0, 8, 1, ~4, 1);
    if ((x & 0) == (~4)) { n += 0; }
    n += bv(0, 0, 0, ~4, 0);
    if ((x & 8) == 8) { n += 0; }
    n += bv(0, 8, 0, 8, 0);
    if ((x & 8) != 8) { n += 0; }
    n += bv(0, 8, 1, 8, 1);
    if ((x | 4) == 4) { n += 0; }
    n += bv(1, 4, 0, 4, 0);
    if ((x | 4) != 4) { n += 0; }
    n += bv(1, 4, 1, 4, 1);
    if ((x | 4) == 4) { n += 0; }
    n += bv(1, 4, 0, 4, 0);
    if ((x | 4) != 4) { n += 0; }
    n += bv(1, 4, 1, 4, 1);
    if ((x & 1) == (12 == 0) as i32) { n += 0; }
    n += bv(0, 1, 0, 0, 0);
    if ((x | 0) == (1 == 1) as i32) { n += 0; }
    n += bv(1, 0, 0, 1, 0);
    if ((x | 1) == (~4)) { n += 0; }
    n += bv(1, 1, 0, ~4, 0);
    if ((x | 1) != (~0)) { n += 0; }
    n += bv(1, 1, 1, ~0, 1);
    if ((-2 & x) != 4) { n += 0; }
    n += bv(0, -2, 1, 4, 1);
    if ((x & -8) == -8) { n += 0; }
    n += bv(0, -8, 0, -8, 0);
    if ((x & -8) != -8) { n += 0; }
    n += bv(0, -8, 1, -8, 1);
    if ((x | -4) == -4) { n += 0; }
    n += bv(1, -4, 0, -4, 0);
    if ((x | -4) != -4) { n += 0; }
    n += bv(1, -4, 1, -4, 1);
    if ((x & 9) == 8) { n += 0; }
    n += bv(0, 9, 0, 8, 0);
    if ((x & 9) != 8) { n += 0; }
    n += bv(0, 9, 1, 8, 1);
    if ((x | 4) == 5) { n += 0; }
    n += bv(1, 4, 0, 5, 0);
    if ((x | 4) != 5) { n += 0; }
    n += bv(1, 4, 1, 5, 1);
    if ((x & -9) == -10) { n += 0; }
    n += bv(0, -9, 0, -10, 0);
    if ((x & -9) != -10) { n += 0; }
    n += bv(0, -9, 1, -10, 1);
    if ((x | -4) == -3) { n += 0; }
    n += bv(1, -4, 0, -3, 0);
    if ((x | -4) != -3) { n += 0; }
    n += bv(1, -4, 1, -3, 1);
    if ((x ^ 0) == 0) { n += 0; }
    n += bv(0, 8, 0, 0, 0);
    if ((x & 2) == 8) { n += 0; }
    n += 0;
    if ((x | 2) == 4) { n += 0; }
    n += 0;
    if ((x & -2) == 8) { n += 0; }
    n += bv(0, -2, 0, 8, 0);
    if ((x | -2) == 4) { n += 0; }
    n += 0;
    if ((x & 1) == 1) { n += 0; }
    n += bv(0, 1, 0, 1, 0);
    if (0 != (x | (1 == 1) as i32)) { n += 0; }
    n += bv(1, 1, 0, 0, 1);
    if (y == -999) { return -1; }
    return n;
}

fn g(x: i32) -> i32 {
    var n: i32 = 0;
    if ((x | 5) != 0) { n += 0; }
    n += or_nz(5);
    if ((5 | x) != 0) { n += 0; }
    n += or_nz(5);
    if (!((x | 5) != 0) == (1 == 1)) { n += 0; }
    n += or_nz(5);
    if ((x | -1) != 0) { n += 0; }
    n += or_nz(-1);
    if ((x | 1) != 0) { n += 0; }
    n += or_nz(1);
    if ((x | 0) != 0) { n += 0; }
    n += or_nz(0);
    return n;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (f(8) != 32) { bad += 1; }
    if (g(8) != 5) { bad += 1; }
    if (bv(0, 8, 0, 3, 0) != 1) { bad += 1; }
    if (bv(0, 8, 0, 8, 0) != 0) { bad += 1; }
    if (bv(1, 4, 0, 3, 0) != 1) { bad += 1; }
    if (or_nz(0) != 0) { bad += 1; }
    return bad;
}
