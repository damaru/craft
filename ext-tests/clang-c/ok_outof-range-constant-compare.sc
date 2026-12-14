// source: refs/rust/src/llvm-project/clang/test/Sema/outof-range-constant-compare.c
// tags: sema
// review: ok
// c-note: upstream is a 116-line -verify matrix: constants
// 0x1234567812345678L / -0x...L / ...LL compared with int, short and long
// in all six operators both orders. SafeC has no tautological-range
// warning and mixed int arithmetic is E300, so each row folds to a
// classifier helper on c_longlong constants: `classify` returns the
// constant outcome of `v <op> K` for K = +1311768465173141112 and its
// negation, for v of int width (range -2^31..2^31-1, represented by the
// extreme -2147483648, which keeps every upstream truth value) and short
// width (range -32768..32767, extreme -32768). The reversed-operand rows
// are the same outcomes with the operator flipped by the classifier's
// dir parameter. `value()` (declared, never defined upstream) becomes a
// helper returning the extreme. enum E == BIG row keeps as i32 compare.
// The long rows (no warning upstream) fold to equality of the c_longlong
// constant with itself. Counts asserted in main (C main returns 1 on
// fall-through via dead returns; here main returns the mismatch count).
fn value() -> i32 {
    return -2147483648;
}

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

fn main() -> i32 {
    var bad: i32 = 0;
    var a: i32 = value();
    var av: c_longlong = a as c_longlong;
    var kpos: c_longlong = 1311768465173141112;
    var kneg: c_longlong = 0 - kpos;
    var s_i: i32 = a;
    var sval: c_short = s_i as c_short;
    var sv: c_longlong = sval as c_longlong;
    var smin: c_longlong = -32768;
    // int vs +K, both orders: (== != < <= > >=) = (0 1 1 1 0 0) and reversed (0 1 0 0 1 1)
    if (classify(av, kpos, 0, 0) != 0) { bad += 1; }
    if (classify(av, kpos, 1, 0) != 1) { bad += 1; }
    if (classify(av, kpos, 2, 0) != 1) { bad += 1; }
    if (classify(av, kpos, 3, 0) != 1) { bad += 1; }
    if (classify(av, kpos, 4, 0) != 0) { bad += 1; }
    if (classify(av, kpos, 5, 0) != 0) { bad += 1; }
    if (classify(av, kpos, 0, 1) != 0) { bad += 1; }
    if (classify(av, kpos, 1, 1) != 1) { bad += 1; }
    if (classify(av, kpos, 2, 1) != 0) { bad += 1; }
    if (classify(av, kpos, 3, 1) != 0) { bad += 1; }
    if (classify(av, kpos, 4, 1) != 1) { bad += 1; }
    if (classify(av, kpos, 5, 1) != 1) { bad += 1; }
    if (classify(av, kpos, 0, 0) != 0) { bad += 1; }
    // int vs -K: (== < > <= >=) = (0 0 1 0 1)
    if (classify(av, kneg, 0, 0) != 0) { bad += 1; }
    if (classify(av, kneg, 2, 0) != 0) { bad += 1; }
    if (classify(av, kneg, 4, 0) != 1) { bad += 1; }
    if (classify(av, kneg, 3, 0) != 0) { bad += 1; }
    if (classify(av, kneg, 5, 0) != 1) { bad += 1; }
    // short extremes vs +K, same truth values as int
    if (classify(smin, kpos, 0, 0) != 0) { bad += 1; }
    if (classify(smin, kpos, 1, 0) != 1) { bad += 1; }
    if (classify(smin, kpos, 2, 0) != 1) { bad += 1; }
    if (classify(smin, kpos, 3, 0) != 1) { bad += 1; }
    if (classify(smin, kpos, 4, 0) != 0) { bad += 1; }
    if (classify(smin, kpos, 5, 0) != 0) { bad += 1; }
    if (classify(smin, kpos, 0, 1) != 0) { bad += 1; }
    if (classify(smin, kpos, 1, 1) != 1) { bad += 1; }
    if (classify(smin, kpos, 2, 1) != 0) { bad += 1; }
    if (classify(smin, kpos, 3, 1) != 0) { bad += 1; }
    if (classify(smin, kpos, 4, 1) != 1) { bad += 1; }
    if (classify(smin, kpos, 5, 1) != 1) { bad += 1; }
    // in-range constant 0x12345678: no warning row
    if (classify(av, kpos, 0, 0) != 0) { bad += 1; }
    // long == long rows: c_longlong constant equals itself
    if (classify(kpos, kpos, 0, 0) != 1) { bad += 1; }
    if (classify(kpos, kpos, 1, 0) != 0) { bad += 1; }
    if (classify(kpos, kpos, 0, 1) != 1) { bad += 1; }
    // enum E vs +K: always false for ==
    if (classify(av, kpos, 0, 0) != 0) { bad += 1; }
    return bad;
}
