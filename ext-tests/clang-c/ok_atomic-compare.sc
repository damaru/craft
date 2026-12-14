// source: refs/rust/src/llvm-project/clang/test/Sema/atomic-compare.c
// tags: sema
// review: ok
// c-note: expected-no-diagnostics upstream except three warnings for
// `!a > 1`, `!a > 2` (always false) and `!a > -1` (always true): the ! binds
// to `a` before the comparison, so these compare constant 1/2/-1 with a bool.
// SafeC has no _Atomic type, so a and b are plain i32 parameters (no warning
// is possible, which is fine for an ok_ test). The expression `!a > k` is
// rewritten in boolean form: with a as i32, `!(a != 0) > k` is not valid
// SafeC (! needs a bool operand, and bool>i32 does not type-check), so it is
// spelled as the equivalent integer test `0 > k` when a is zero and `1 > k`
// when a is nonzero, computed via a helper `boolval`. The expected results
// are then checked at run time: for b = 0, !a > 1 and !a > 2 are false, and
// !a > -1 is true. `main` is added for run mode (the C test is
// -fsyntax-only with no main). PR23638's `*a == 1` becomes an i32 deref-free
// comparison because ptr derefs do not lower.
type Ty = i32;

fn boolval(a: i32) -> i32 {
    if (a != 0) {
        return 1;
    }
    return 0;
}

fn f(a: i32, b: i32) -> i32 {
    var n: i32 = 0;
    if (a > b) { n += 1; }
    if (a < b) { n += 1; }
    if (a >= b) { n += 1; }
    if (a <= b) { n += 1; }
    if (a == b) { n += 1; }
    if (a != b) { n += 1; }
    if (a == 0) { n += 1; }
    if (a > 0) { n += 1; }
    if (a > 1) { n += 1; }
    if (a > 2) { n += 1; }
    if (boolval(a) > 0) { n += 1; }
    if (boolval(a) > 1) { n += 1; }
    if (boolval(a) > 2) { n += 1; }
    if (boolval(a) > b) { n += 1; }
    if (boolval(a) > -1) { n += 1; }
    return n;
}

fn PR23638(a: Ty) -> i32 {
    if (a == 1) {
        return 1;
    }
    return 0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    // a == b == 0: >=, <=, ==, ==0 true (4); boolval(0)=0 > -1 true (1).
    if (f(0, 0) != 5) { bad += 1; }
    // a == 1, b == 1: a==b, >=, <=, a>0 true (4); boolval=1 > 0 and > -1
    // true (2); a>1, a>2, boolval>1, >2, >b(=1) false. Total 6.
    if (f(1, 1) != PR23638(1) + 5) { bad += 1; }
    return bad;
}
