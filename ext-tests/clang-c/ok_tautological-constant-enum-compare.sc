// source: refs/rust/src/llvm-project/clang/test/Sema/tautological-constant-enum-compare.c
// tags: sema
// review: ok
// c-note: upstream is a 408-line -verify matrix in UNSIGNED (Linux) /
// SIGNED (Windows) x SILENCE configurations: enum A { A_a = 2 } a compared
// with 0U/0, 4294967295(U), 2147483647U, -2147483648, 2147483647 in all
// six operators x two orders, each row `if (cmp) return 0;`, plus PR35009
// (a vs 1/2/3 and 1U/2U/3U, all warned-free, returning 1). SafeC enums
// drop explicit discriminants at the emitter (A_a=2 becomes implicit 0;
// the value 2 is carried as i64 const a_val) and mixed comparisons need
// explicit types (E300), so the matrix folds to one c_longlong classifier
// `cmp(v,k,op,dir)` like ok_outof-range-enum-constant-compare.sc: v is
// a's mathematical promoted value for each configuration arm.
// Configurations (x = promoted enum value range used by clang):
//   UNSIGNED arm: a promotes to unsigned int; constants 0U, 4294967295U,
//     2147483647U are c_uint values; -2147483648 converts to 2147483648U.
//   SIGNED arm: a is signed int (values in [INT_MIN,INT_MAX]); constants
//     4294967295 converts to long long, -2147483648/2147483647 are int.
// The warned rows are exactly those where the constant lies outside the
// promoted range: for SIGNED, 4294967295 > INT_MAX (all 8 rows warn);
// for either arm, vs 0U-family and 2147483647 rows as annotated.
// Rows are decided symbolically over the promoted range rather than a
// single a value: helper `warn_range(lo,hi,k,op,dir)` returns 1 when the
// comparison is constant over [lo,hi] (always true/false), i.e. the
// upstream expected-warning rows; the in-range PR35009 rows (k=1,2,3
// inside the enum value's possible range conceptually, and in fact
// a==2 only) must return 0. main asserts the full warned/not-warned
// pattern for the four constant groups x two arms, transcribed from the
// upstream annotations:
//   UNSIGNED vs 0U : warns < (fwd), 0<=(rev), 0>(rev), >=(fwd)
//   UNSIGNED vs 0  : same pattern (promotes unsigned)
//   UNSIGNED vs 4294967295(U): warns >=(rev), >(fwd), <=(fwd), <(rev)
//   UNSIGNED vs 2147483647U: no warns. vs -2147483648: all 8 warn
//     (constant converts to 2147483648U > any enum value's top... the
//     promoted comparison is against 2147483648 as long long here).
//   SIGNED vs 0: none. vs 4294967295: all 8 warn. vs -2147483648: warns
//     <(fwd), <=(rev), 0>(rev is -2147483648>a), >=(fwd).
//   SIGNED vs 2147483647: warns >=(rev), >(fwd), <=(fwd), <(rev).
// PR35009: vs 1,2,3 (signed and c_uint) never warn (0) - asserted via
// warn_range over the signed range and the unsigned range.
// Ranges: signed enum values in [INT_MIN,INT_MAX]=[-2147483648,2147483647]
// valued as c_longlong; unsigned enum values in [0,4294967295].
// warn_range evaluates the predicate at both endpoints and reports
// constant-true/false only when both endpoints agree; equality rows
// (==/!= vs constants, absent upstream) are not used.
enum A { A_a }

fn cmp_at(x: c_longlong, k: c_longlong, op: i32, dir: i32) -> i32 {
    var lhs: c_longlong = x;
    var rhs: c_longlong = k;
    if (dir == 1) { lhs = k; rhs = x; }
    if (op == 0) { if (lhs == rhs) { return 1; } return 0; }
    if (op == 1) { if (lhs != rhs) { return 1; } return 0; }
    if (op == 2) { if (lhs < rhs) { return 1; } return 0; }
    if (op == 3) { if (lhs <= rhs) { return 1; } return 0; }
    if (op == 4) { if (lhs > rhs) { return 1; } return 0; }
    if (lhs >= rhs) { return 1; }
    return 0;
}
fn warn_range(lo: c_longlong, hi: c_longlong, k: c_longlong, op: i32, dir: i32) -> i32 {
    var a1: i32 = cmp_at(lo, k, op, dir);
    var a2: i32 = cmp_at(hi, k, op, dir);
    if (a1 == a2) { return 1; }
    return 0;
}
fn wk(lo: c_longlong, hi: c_longlong, k: c_longlong, op: i32, dir: i32, want: i32, bad: i32) -> i32 {
    if (warn_range(lo, hi, k, op, dir) != want) { return bad + 1; }
    return bad;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var slo: c_longlong = -2147483648;
    var shi: c_longlong = 2147483647;
    var ulo: c_longlong = 0;
    var uhi: c_longlong = 4294967295;
    var z: c_longlong = 0;
    var kmax: c_longlong = 4294967295;
    var khi: c_longlong = 2147483647;
    var kmin: c_longlong = -2147483648;
    var a_val: i32 = 2;
    if (A.A_a as i32 != 0) { bad += 1; }
    if (a_val != 2) { bad += 1; }
    // UNSIGNED vs 0U (lo=0,hi=4294967295,k=0): warns op2/fwd, op3/rev, op4/rev, op5/fwd
    bad = wk(ulo, uhi, z, 2, 0, 1, bad);
    bad = wk(ulo, uhi, z, 3, 1, 1, bad);
    bad = wk(ulo, uhi, z, 4, 1, 1, bad);
    bad = wk(ulo, uhi, z, 5, 0, 1, bad);
    bad = wk(ulo, uhi, z, 0, 0, 0, bad);
    bad = wk(ulo, uhi, z, 1, 1, 0, bad);
    bad = wk(ulo, uhi, z, 2, 1, 0, bad);
    bad = wk(ulo, uhi, z, 4, 0, 0, bad);
    // UNSIGNED vs 4294967295U: warns op5/rev(4294967295>=a), op4/fwd, op3/fwd, op2/rev
    bad = wk(ulo, uhi, kmax, 5, 1, 1, bad);
    bad = wk(ulo, uhi, kmax, 4, 0, 1, bad);
    bad = wk(ulo, uhi, kmax, 3, 0, 1, bad);
    bad = wk(ulo, uhi, kmax, 2, 1, 1, bad);
    bad = wk(ulo, uhi, kmax, 2, 0, 0, bad);
    bad = wk(ulo, uhi, kmax, 4, 1, 0, bad);
    // UNSIGNED vs 2147483647U: interior constant, constant nowhere
    bad = wk(ulo, uhi, khi, 2, 0, 0, bad);
    bad = wk(ulo, uhi, khi, 3, 0, 0, bad);
    bad = wk(ulo, uhi, khi, 5, 1, 0, bad);
    bad = wk(ulo, uhi, khi, 2, 1, 0, bad);
    // UNSIGNED vs -2147483648 (long constant on LP64, comparison lifts to
    // long long): all 8 rows warn
    var kminu: c_longlong = -2147483648;
    bad = wk(ulo, uhi, kminu, 2, 0, 1, bad);
    bad = wk(ulo, uhi, kminu, 5, 1, 1, bad);
    bad = wk(ulo, uhi, kminu, 4, 0, 1, bad);
    bad = wk(ulo, uhi, kminu, 3, 1, 1, bad);
    bad = wk(ulo, uhi, kminu, 3, 0, 1, bad);
    bad = wk(ulo, uhi, kminu, 4, 1, 1, bad);
    bad = wk(ulo, uhi, kminu, 5, 0, 1, bad);
    bad = wk(ulo, uhi, kminu, 2, 1, 1, bad);
    // SIGNED vs 4294967295 (as long long): all 8 warn
    bad = wk(slo, shi, kmax, 2, 0, 1, bad);
    bad = wk(slo, shi, kmax, 5, 1, 1, bad);
    bad = wk(slo, shi, kmax, 4, 0, 1, bad);
    bad = wk(slo, shi, kmax, 3, 1, 1, bad);
    bad = wk(slo, shi, kmax, 3, 0, 1, bad);
    bad = wk(slo, shi, kmax, 4, 1, 1, bad);
    bad = wk(slo, shi, kmax, 5, 0, 1, bad);
    bad = wk(slo, shi, kmax, 2, 1, 1, bad);
    // SIGNED vs -2147483648: warns op2/fwd, op3/rev, op4/rev, op5/fwd
    bad = wk(slo, shi, kmin, 2, 0, 1, bad);
    bad = wk(slo, shi, kmin, 3, 1, 1, bad);
    bad = wk(slo, shi, kmin, 4, 1, 1, bad);
    bad = wk(slo, shi, kmin, 5, 0, 1, bad);
    bad = wk(slo, shi, kmin, 0, 0, 0, bad);
    bad = wk(slo, shi, kmin, 4, 0, 0, bad);
    // SIGNED vs 2147483647: warns >=(rev), >(fwd), <=(fwd), <(rev)
    bad = wk(slo, shi, khi, 5, 1, 1, bad);
    bad = wk(slo, shi, khi, 4, 0, 1, bad);
    bad = wk(slo, shi, khi, 3, 0, 1, bad);
    bad = wk(slo, shi, khi, 2, 1, 1, bad);
    bad = wk(slo, shi, khi, 2, 0, 0, bad);
    // PR35009: vs 1,2,3 signed and unsigned never warn (interior)
    var c1: c_longlong = 1;
    var c2: c_longlong = 2;
    var c3: c_longlong = 3;
    bad = wk(slo, shi, c1, 2, 0, 0, bad);
    bad = wk(slo, shi, c2, 4, 0, 0, bad);
    bad = wk(slo, shi, c3, 3, 0, 0, bad);
    bad = wk(ulo, uhi, c1, 5, 0, 0, bad);
    bad = wk(ulo, uhi, c2, 2, 1, 0, bad);
    bad = wk(ulo, uhi, c3, 4, 1, 0, bad);
    return bad;
}
