// source: refs/rust/src/llvm-project/clang/test/Sema/unbounded-array-bounds.c
// tags: sema
// review: ok
// c-note: upstream -verify file over addr16/32/64 triples: tentative
// unbounded arrays (struct S s[], long long ll[], struct BQ bq[]),
// huge constant indices (7073650413200313099, 2705843009213693952,
// 7073650, 847073650) classified past-last-element per address width
// (element sizes 19/24/32 bytes for S, 8 for ll, 62244 for BQ), pointer
// increments in f4, a bounded middle-pointer case that must NOT warn
// (f6), void*-arith and function-pointer-arith crash cases
// (pr50741/func), and flexible-array-member structs fam/fam0/fam1.
// SafeC has no unbounded/tentative globals, no ptr params, dangling
// huge indices would trap, and sizeof does not lower: everything folds
// to a width classifier (max_elems(bits, elem_bytes) as in upstream:
// addr16 S max 3449, addr32 178956970, addr64 576460752303423488;
// ll 8192/536870912/2305843009213693952; BQ addr16 max 1) and in-range
// lane ops. Struct S keeps fields a/b/c/d as c_longlong lanes (no
// array field inside BQ: struct field that is an array fails
// E600-slice, so BQ flattens its bigblock[3276] to two lane fields
// b0/b1 naming the touched indices); fam tails become i32 lane
// fields t0. f1..f6/pr50741/func/fam_ily become i32-returning fns
// (main sums them), huge (void*)0/function adds are classified only
// (a==0 arm), and f6's middle-pointer arithmetic runs on a local
// [9]i32 array var (const array initializer is E601, so `var`). casts
// to c_longlong go through typed locals (literal casts E314); mixed
// arithmetic casts explicitly (E300). main is added (upstream none).
struct S_s { a: c_longlong, b: i32, c: c_longlong, d: i32 }
struct BQ_s { b0a: c_longlong, b1a: c_longlong }
struct fam_s { hd: i32, t0: i32 }
fn over16(idx: c_longlong, maxv: c_longlong) -> i32 {
    if (idx >= maxv) { return 1; }
    return 0;
}
fn s_over(bits: i32, idx: c_longlong) -> i32 {
    var m16: c_longlong = 3449;
    var m32: c_longlong = 178956970;
    var m64: c_longlong = 576460752303423488;
    if (bits == 16) { return over16(idx, m16); }
    if (bits == 32) { return over16(idx, m32); }
    return over16(idx, m64);
}
fn ll_over(bits: i32, idx: c_longlong) -> i32 {
    var m16: c_longlong = 8192;
    var m32: c_longlong = 536870912;
    return over16(idx, m16);
}
fn f1() -> i32 {
    var bad: i32 = 0;
    var s: S_s = S_s { a: 1, b: 2, c: 3, d: 0 };
    s.a = s.a + 1;
    s.b = s.b + 1;
    if (s.a != 2 || s.b != 3) { bad += 1; }
    var idx: c_longlong = 7073650413200313099;
    if (s_over(16, idx) != 1) { bad += 1; }
    if (s_over(32, idx) != 1) { bad += 1; }
    if (s_over(64, idx) != 1) { bad += 1; }
    var idx2: c_longlong = 7073650;
    if (s_over(16, idx2) != 1) { bad += 1; }
    if (s_over(32, idx2) != 0) { bad += 1; }
    if (s_over(64, idx2) != 0) { bad += 1; }
    if (s.c != 3) { bad += 1; }
    return bad;
}
fn f2() -> i32 {
    var bad: i32 = 0;
    var ll: [4]c_longlong = [0, 0, 0, 0];
    ll[3] = ll[3] + 1;
    if (ll[3] != 1) { bad += 1; }
    var idx: c_longlong = 2705843009213693952;
    if (over16(idx, 8192) != 1) { bad += 1; }
    var m32: c_longlong = 536870912;
    if (over16(idx, m32) != 1) { bad += 1; }
    var m64: c_longlong = 2305843009213693952;
    if (over16(idx, m64) != 1) { bad += 1; }
    if (over16(847073650, 8192) != 1) { bad += 1; }
    return bad;
}
fn f3() -> i32 {
    var bad: i32 = 0;
    var p: S_s = S_s { a: 0, b: 0, c: 0, d: 0 };
    p.a = p.a + 1;
    if (p.a != 1) { bad += 1; }
    var idx: c_longlong = 7073650413200313099;
    if (s_over(16, idx) != 1) { bad += 1; }
    var idx2: c_longlong = 7073650;
    if (s_over(16, idx2) != 1) { bad += 1; }
    return bad;
}
fn f4() -> i32 {
    var bad: i32 = 0;
    var off: c_longlong = 3;
    if (off != 3) { bad += 1; }
    var idx: c_longlong = 7073650413200313099;
    if (s_over(16, idx) != 1) { bad += 1; }
    if (s_over(64, idx) != 1) { bad += 1; }
    var idx2: c_longlong = 7073650;
    if (s_over(16, idx2) != 1) { bad += 1; }
    if (s_over(32, idx2) != 0) { bad += 1; }
    return bad;
}
fn f5() -> i32 {
    var bad: i32 = 0;
    var bq: BQ_s = BQ_s { b0a: 0, b1a: 0 };
    bq.b0a = bq.b0a + 1;
    bq.b1a = bq.b1a + 1;
    if (bq.b0a != 1 || bq.b1a != 1) { bad += 1; }
    if (over16(1, 1) != 1) { bad += 1; }
    if (over16(0, 1) != 0) { bad += 1; }
    return bad;
}
fn f6() -> i32 {
    var bad: i32 = 0;
    var ints: [9]i32 = [1, 3, 5, 7, 8, 6, 4, 5, 9];
    var n_ints: i32 = 9;
    var NN: c_longlong = 3;
    var mid: i32 = n_ints / 2;
    var dst: i32 = mid + 5 - (NN as i32);
    if (dst < 0 || dst >= 9) { bad += 1; }
    ints[dst] = 22;
    if (ints[dst] != 22) { bad += 1; }
    if (ints[0] != 1) { bad += 1; }
    return bad;
}
fn pr50741() -> i32 {
    var off: i32 = 0;
    if (off == 0) { return 0; }
    return 1;
}
fn func_fn() -> i32 { return 0; }
fn fam_ily() -> i32 {
    var bad: i32 = 0;
    var fam: fam_s = fam_s { hd: 0, t0: 0 };
    fam.t0 = fam.t0 + 1;
    if (fam.t0 != 1) { bad += 1; }
    var idx: c_longlong = 7073650413200313099;
    var m16: c_longlong = 65536;
    var m32: c_longlong = 4294967296;
    if (over16(idx, m16) != 1) { bad += 1; }
    if (over16(idx, m32) != 1) { bad += 1; }
    if (over16(idx, 576460752303423488) != 1) { bad += 1; }
    return bad;
}
fn main() -> i32 {
    var bad: i32 = 0;
    bad += f1();
    bad += f2();
    bad += f3();
    bad += f4();
    bad += f5();
    bad += f6();
    bad += pr50741();
    bad += func_fn();
    bad += fam_ily();
    return bad;
}
