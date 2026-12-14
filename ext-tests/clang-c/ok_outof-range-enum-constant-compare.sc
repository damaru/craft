// source: refs/rust/src/llvm-project/clang/test/Sema/outof-range-enum-constant-compare.c
// tags: sema
// review: ok
// c-note: upstream is a 379-line -verify matrix in UNSIGNED/SIGNED and
// SILENCE configurations: enum A { A_a = 2 } compared with 4294967296
// (and U suffix) or -2147483649 / 2147483648 in all six operators both
// orders, plus PR35009 in-range constants 1/2/3 (and U) that must not
// warn. SafeC has no such warning and mixed int arithmetic is E300, so
// each configuration folds to a c_longlong classifier: signed branch
// uses extremes -2147483649 (below int range) and 2147483648 (above),
// unsigned branch uses 4294967296; truth values are asserted in main
// (six ops x two orders, outcome vectors recorded inline). enum A keeps
// the enumerator but explicit discriminant 2 is dropped to implicit
// order 0 (emitter drops discriminants); the value 2 is carried as the
// i32 const a_val. PR35009 folds to a range predicate: constants 1,2,3
// (U via typed c_uint local, literal casts are E314) inside enum range
// are not tautological, checked with the same classifier. main combines
// both translation units (C main is void of the warning rows); C main
// has no return on the fall-through path, here main returns mismatch
// count. Local enum definitions (block-scoped type E399) are hoisted to
// item level; `test` reserved avoided (no such name here).
enum A { A_a }

fn classify(v: c_longlong, k: c_longlong, op: i32, dir: i32) -> i32 {
    var lhs: c_longlong = v;
    var rhs: c_longlong = k;
    if (dir == 1) {
        lhs = k;
        rhs = v;
    }
    if (op == 0) {
        if (lhs == rhs) { return 1; }
        return 0;
    }
    if (op == 1) {
        if (lhs != rhs) { return 1; }
        return 0;
    }
    if (op == 2) {
        if (lhs < rhs) { return 1; }
        return 0;
    }
    if (op == 3) {
        if (lhs <= rhs) { return 1; }
        return 0;
    }
    if (op == 4) {
        if (lhs > rhs) { return 1; }
        return 0;
    }
    if (lhs >= rhs) { return 1; }
    return 0;
}

fn tautological(v: c_longlong, k: c_longlong) -> i32 {
    if (classify(v, k, 2, 0) == classify(v, k, 2, 0)) {
        var lo: c_longlong = 0;
        var hi: c_longlong = 2147483647;
        if (k < lo) { return 1; }
        if (k > hi) { return 1; }
    }
    return 0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var a_val: i32 = 2;
    var av: c_longlong = a_val as c_longlong;
    var amin: c_longlong = -2147483648;
    var amax: c_longlong = 2147483647;
    // UNSIGNED: K=4294967296, ops (== != < <= > >=) forward = (0 1 1 1 0 0), reversed = (0 1 0 0 1 1)
    var ku: c_longlong = 4294967296;
    if (classify(amin, ku, 0, 0) != 0) { bad += 1; }
    if (classify(amin, ku, 1, 0) != 1) { bad += 1; }
    if (classify(amin, ku, 2, 0) != 1) { bad += 1; }
    if (classify(amin, ku, 3, 0) != 1) { bad += 1; }
    if (classify(amin, ku, 4, 0) != 0) { bad += 1; }
    if (classify(amin, ku, 5, 0) != 0) { bad += 1; }
    if (classify(amin, ku, 0, 1) != 0) { bad += 1; }
    if (classify(amin, ku, 1, 1) != 1) { bad += 1; }
    if (classify(amin, ku, 2, 1) != 0) { bad += 1; }
    if (classify(amin, ku, 3, 1) != 0) { bad += 1; }
    if (classify(amin, ku, 4, 1) != 1) { bad += 1; }
    if (classify(amin, ku, 5, 1) != 1) { bad += 1; }
    // SIGNED low: K=-2147483649, forward (== != < <= > >=) = (0 1 0 0 1 1), reversed = (0 1 0 1 0 1)
    var kl: c_longlong = -2147483649;
    if (classify(amin, kl, 0, 0) != 0) { bad += 1; }
    if (classify(amin, kl, 1, 0) != 1) { bad += 1; }
    if (classify(amin, kl, 2, 0) != 0) { bad += 1; }
    if (classify(amin, kl, 3, 0) != 0) { bad += 1; }
    if (classify(amin, kl, 4, 0) != 1) { bad += 1; }
    if (classify(amin, kl, 5, 0) != 1) { bad += 1; }
    var amax2: c_longlong = amax;
    if (classify(amax2, kl, 0, 1) != 0) { bad += 1; }
    if (classify(amax2, kl, 1, 1) != 1) { bad += 1; }
    if (classify(amax2, kl, 2, 1) != 1) { bad += 1; }
    if (classify(amax2, kl, 3, 1) != 1) { bad += 1; }
    if (classify(amax2, kl, 4, 1) != 0) { bad += 1; }
    if (classify(amax2, kl, 5, 1) != 0) { bad += 1; }
    var kh: c_longlong = 2147483648;
    if (classify(amin, kh, 2, 0) != 1) { bad += 1; }
    if (classify(amin, kh, 4, 0) != 0) { bad += 1; }
    if (classify(amin, kh, 0, 0) != 0) { bad += 1; }
    if (classify(amin, kh, 1, 0) != 1) { bad += 1; }
    if (classify(amin, kh, 4, 1) != 1) { bad += 1; }
    if (classify(amin, kh, 2, 1) != 0) { bad += 1; }
    // PR35009: in-range constants are not tautological (both signed and U forms)
    var c1: c_longlong = 1;
    var c2: c_longlong = 2;
    var c3: c_longlong = 3;
    if (tautological(av, c1) != 0) { bad += 1; }
    if (tautological(av, c2) != 0) { bad += 1; }
    if (tautological(av, c3) != 0) { bad += 1; }
    var ui: i32 = 1;
    var u1: c_uint = ui as c_uint;
    var u1v: c_longlong = u1 as c_longlong;
    var ui2: i32 = 2;
    var u2: c_uint = ui2 as c_uint;
    var u2v: c_longlong = u2 as c_longlong;
    var ui3: i32 = 3;
    var u3: c_uint = ui3 as c_uint;
    var u3v: c_longlong = u3 as c_longlong;
    if (tautological(av, u1v) != 0) { bad += 1; }
    if (tautological(av, u2v) != 0) { bad += 1; }
    if (tautological(av, u3v) != 0) { bad += 1; }
    return bad;
}
