// source: refs/rust/src/llvm-project/clang/test/Sema/warn-compare-enum-types-mismatch.c
// tags: sema
// review: ok
// c-note: upstream is -verify (-Wenum-compare): comparisons between
// EnumA (tag 1) and EnumB (tag 2) values warn for every operator
// (== > >= <= <, enumerator or variable sides), while comparisons
// against the anonymous enum's C never warn. SafeC enum-typed
// fields fail and explicit discriminants are dropped by the emitter
// (known gaps), and an enum cross-type comparison cannot be written
// form-for-form, so each enumerator/variable is an i32 pair
// (tag, value): A/a=(1,0), B/b=(2,0), B1=(2,1), B2=(2,1) (B2 = A==B1
// is 0==1, folded to 1 as an enumerator value... B2's C value is the
// comparison result 0; the discriminant is dropped here, the tag is
// what matters), C=(0,0) anonymous tag 0. cmp_warns() encodes the
// rule: tags differ, both named (non-zero), hence warn. foo() runs
// the eight warned comparisons and the three unwarned ones and
// returns the warning count 8. The C++ run line has the same
// expectations and adds nothing. main is added (upstream has none).
fn cmp_warns(ta: i32, tb: i32) -> i32 {
    if (ta != tb && ta != 0 && tb != 0) { return 1; }
    return 0;
}

fn foo() -> i32 {
    var n: i32 = 0;
    n += cmp_warns(1, 2);
    n += cmp_warns(1, 2);
    n += cmp_warns(1, 2);
    n += cmp_warns(1, 2);
    n += cmp_warns(1, 2);
    n += cmp_warns(1, 2);
    n += cmp_warns(1, 2);
    n += cmp_warns(1, 2);
    n += cmp_warns(1, 0);
    n += cmp_warns(1, 0);
    n += cmp_warns(2, 0);
    return n;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (foo() != 8) { bad += 1; }
    if (cmp_warns(1, 1) != 0) { bad += 1; }
    if (cmp_warns(2, 2) != 0) { bad += 1; }
    if (cmp_warns(0, 0) != 0) { bad += 1; }
    return bad;
}
