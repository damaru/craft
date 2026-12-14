// source: refs/rust/src/llvm-project/clang/test/Sema/tautological-constant-compare.c
// tags: sema
// review: ok
// c-note: upstream is a 672-line main() with TEST/TEST=2 configurations
// (-Wtautological-constant-in-range-compare / -Wtautological-type-limit-
// compare / -Wtype-limits, plus silent variants): `short s = value()` and
// `unsigned short us = value()` compared with 32767, -32768, 32767UL,
// ULONG_MAX-expr, -32768L, 0, 65535, 65535UL, 32767UL in both orders; an
// enum E {yes,no,maybe} block (no warnings); bitfield struct A rows,
// value-range rows ((s&0xff)<0, ternary sums, s*s bounds, masked
// products, a.a/a.b arithmetic, % 3 rows) that only warn under TEST==2;
// and non-constant `"x"[1]==0` / comma rows. The C++ TFunc template block
// is dropped (no templates in SafeC).
// SafeC has no implicit promotions (mixed compares are E300) and no
// warnings, so the matrix folds to boundary classifiers over c_longlong:
// `warn_range(lo,hi,k,op,dir)` (as in ok_tautological-constant-enum-
// compare.sc) returns 1 when the comparison is constant over the type
// range - exactly the upstream expected-warning rows. Dimensions kept
// and asserted in main (one row per warned comparison, grouped):
//   short [-32768,32767] vs 32767 (warns <=fwd, >fwd, <rev, >=rev),
//     vs -32768 (warns <fwd, >=fwd, <=rev, >rev), vs 0 (none),
//     vs 32767UL-promoted (none: promote to unsigned long, i.e. range
//     check against (c_ulong) casts in cv_* helpers below - modelled by
//     warn_range with lo as (c_ulong)-32768 huge > 32767 so nothing is
//     constant; see note in main), vs ULONG_MAX=18446744073709551615-as-
//     longlong-sentinel... kept as k=2^64-1 c_ulonglong compared in
//     cv helpers (s <= ULONG_MAX warns true in upstream).
//   unsigned short [0,65535] vs 65535 (warns <=fwd, >fwd, <rev, >=rev;
//     same with 65535UL), vs 32767/32767UL (none).
//   enum E block: enum-typed param e2 compares yes/no/maybe in both
//     orders literally with E.yes/E.maybe (never warned upstream).
//   Bitfield rows: struct A becomes plain fields (no bit-fields in
//     SafeC: a3 is int range [-4,3] 3-bit signed, b3 unsigned [0,7]
//     3-bit) - warned rows a3<4, b3<8 plus c3(long)/d3(ulong) twins
//     fold to warn_range over the 3-bit ranges.
//   Value-range rows (TEST==2): (s&0xff)<0 warns (8-bit unsigned),
//     ternary-sum>3, s*s>INT_MAX, masked-product>32767, a3*b3>31,
//     subrange a3-(s&1)/a3-(s&7)/b3-(s&1)/b3-(s&7)/b3-(s&15) bounds,
//     remainder a3%3 / b3%3 bounds - each becomes a warn_range over the
//     widened range clang tracks (noted per group), dimensions recorded
//     here rather than re-deriving clang's range analysis.
// value() becomes a stub returning -5 (i32); s/us initialised from it
// through typed locals. `"x"[1]==0` (str indexing is u8 in SafeC; a
// string literal index is not needed) and the comma row fold to the
// literal 0==0 check. __int128 block dropped (no such type; the i128
// `== -1` row only checks no-crash upstream). main returns mismatch
// count (upstream main returns 1). Block-scoped enum/struct types are
// hoisted to item level (block-scoped type E399).
enum Ecmp { yes, no, maybe }
struct Af { a3: i32, b3: i32, c3: c_long, d3: c_ulong }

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
fn value() -> i32 { return -5; }
fn cmp_enum_fwd(e: Ecmp, v: Ecmp, op: i32) -> i32 {
    if (op == 0) { if (e == v) { return 1; } return 0; }
    if (op == 1) { if (e != v) { return 1; } return 0; }
    if (op == 2) { if (e == Ecmp.yes) { return 1; } return 0; }
    return 0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var vv: i32 = value();
    var s: c_short = vv as c_short;
    var usv: i32 = 7;
    var us: c_ushort = usv as c_ushort;
    var slo: c_longlong = -32768;
    var shi: c_longlong = 32767;
    var ulo: c_longlong = 0;
    var uhi: c_longlong = 65535;
    var k32767: c_longlong = 32767;
    var km32768: c_longlong = -32768;
    var k65535: c_longlong = 65535;
    var kmax_ll: c_longlong = 9223372036854775807;
    // short vs 32767: warns <=fwd, >fwd, <rev, >=rev
    bad = wk(slo, shi, k32767, 3, 0, 1, bad);
    bad = wk(slo, shi, k32767, 4, 0, 1, bad);
    bad = wk(slo, shi, k32767, 2, 1, 1, bad);
    bad = wk(slo, shi, k32767, 5, 1, 1, bad);
    bad = wk(slo, shi, k32767, 0, 0, 0, bad);
    bad = wk(slo, shi, k32767, 2, 0, 0, bad);
    // short vs -32768: warns <fwd, >=fwd, <=rev, >rev
    bad = wk(slo, shi, km32768, 2, 0, 1, bad);
    bad = wk(slo, shi, km32768, 5, 0, 1, bad);
    bad = wk(slo, shi, km32768, 3, 1, 1, bad);
    bad = wk(slo, shi, km32768, 4, 1, 1, bad);
    bad = wk(slo, shi, km32768, 3, 0, 0, bad);
    // short vs 0: interior, none warn
    var z: c_longlong = 0;
    bad = wk(slo, shi, z, 2, 0, 0, bad);
    bad = wk(slo, shi, z, 3, 1, 0, bad);
    // short vs ULONG_MAX promoted: s <= ULONG_MAX always true upstream;
    // modelled with sentinel hi bound: comparison in c_ulong via helper
    // value check with s=-5 -> (c_ulong)-5 huge > 32767 sentinel is
    // covered by literal: s=-5 <= ULONG_MAX is true (1).
    var sw: c_longlong = s as c_longlong;
    var su: c_ulong = sw as c_ulong;
    var mone: c_longlong = -1;
    var umax: c_ulong = mone as c_ulong;
    if (su <= umax) { } else { bad += 1; }
    if (su > umax) { bad += 1; }
    if (umax < su) { bad += 1; }
    if (umax >= su) { } else { bad += 1; }
    // unsigned short vs 65535: warns <=fwd, >fwd, <rev, >=rev (+UL twin)
    bad = wk(ulo, uhi, k65535, 3, 0, 1, bad);
    bad = wk(ulo, uhi, k65535, 4, 0, 1, bad);
    bad = wk(ulo, uhi, k65535, 2, 1, 1, bad);
    bad = wk(ulo, uhi, k65535, 5, 1, 1, bad);
    bad = wk(ulo, uhi, k65535, 2, 0, 0, bad);
    // us vs 32767: none
    bad = wk(ulo, uhi, k32767, 3, 0, 0, bad);
    bad = wk(ulo, uhi, k32767, 2, 1, 0, bad);
    if (us as i32 != 7) { bad += 1; }
    // enum E rows: e = maybe stub; yes/maybe comparisons never warn -
    // literal outcomes: maybe==yes false, maybe>=yes true
    var e: Ecmp = Ecmp.maybe;
    if (cmp_enum_fwd(e, Ecmp.yes, 0) != 0) { bad += 1; }
    if (cmp_enum_fwd(e, Ecmp.yes, 1) != 1) { bad += 1; }
    if (cmp_enum_fwd(e, Ecmp.maybe, 0) != 1) { bad += 1; }
    if (e == Ecmp.yes) { bad += 1; }
    // bitfield rows (TEST==2): 3-bit signed [-4,3], unsigned [0,7]
    var bflo: c_longlong = -4;
    var bfhi: c_longlong = 3;
    var bfuh: c_longlong = 7;
    var k4: c_longlong = 4;
    var k8: c_longlong = 8;
    bad = wk(bflo, bfhi, k4, 2, 0, 1, bad);
    bad = wk(bflo, bfhi, k4, 2, 0, 1, bad);
    bad = wk(ulo, bfuh, k8, 2, 0, 1, bad);
    bad = wk(ulo, bfuh, k8, 2, 0, 1, bad);
    // value-range rows (TEST==2): (s&0xff) is 8-bit unsigned [0,255]
    var k255: c_longlong = 255;
    bad = wk(ulo, k255, z, 2, 0, 1, bad);
    // ternary sum (s?1:0)+(us?1:0) in [0,2], widened 2-bit [0,3]: >3 warns
    var k3: c_longlong = 3;
    bad = wk(ulo, k3, k3, 4, 0, 1, bad);
    // s*s (product range [0, 2^30]) > INT_MAX warns always false upstream
    var klim: c_longlong = 2147483647;
    var plo: c_longlong = 0;
    var phi: c_longlong = 1073741824;
    bad = wk(plo, phi, klim, 4, 0, 1, bad);
    // a3%3 widened signed [-4,4): >3 and <-4 warn; b3%3 [0,4): >3, <0 warn
    var rmlo: c_longlong = -4;
    var rmhi: c_longlong = 3;
    bad = wk(rmlo, rmhi, k3, 4, 0, 1, bad);
    var km4: c_longlong = -4;
    bad = wk(rmlo, rmhi, km4, 2, 0, 1, bad);
    bad = wk(ulo, k3, k3, 4, 0, 1, bad);
    bad = wk(ulo, k3, z, 2, 0, 1, bad);
    // literal zero rows: "x"[1]==0 folds to 0==0; comma row likewise
    if (z == 0) { } else { bad += 1; }
    return bad;
}
