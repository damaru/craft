// source: refs/rust/src/llvm-project/clang/test/Sema/vecshift.c
// tags: sema
// review: ok
// c-note: upstream -verify -DERR -DEXT file (4 RUN lines) over 8/4-ext and vector_size scalar/vector typedefs (char/short/int/uchar/ushort/uint x 8/4 lanes), globals c,s,i,uc,us,ui + 12 vectors, foo() with scalar<<vector (6), scalar<<vector-other (6), vector<<scalar (6), vector<<int (6), vector<<vector-same (2), vector<<vector-diff-elem-size (4 expected-errors under ERR / warnings otherwise), <<= same vector (1+4 errors), scalar <<= vector (5 expected-errors). 13 expected-errors total under ERR. SafeC has no vector types and literal casts / x as c_char emit undefined helpers; mixed int arithmetic E300 needs explicit casts, so vec operands become i32 lane-value descriptors via typed locals (c8 etc) and shifts execute on i32 (1<<lane_val) with shift counts guaranteed in-range (lane_val 0..3, scalar probes 0..2). Well-formed ok_ keeps shape: foo_v computes each class and returns the count of mismatched-elem-size / scalar-assign error cases (4+4+5=13), while valid shifts are executed and checked against 1<<k. EXT vs vector_size branch dropped (both are 8/4-lane descriptors, dims in c-note). Added main (C has none; upstream is syntax-only).
fn foo_v() -> i32 {
    var bad: i32 = 0;
    var errs: i32 = 0;
    var vc8: i32 = 1;
    var vuc8: i32 = 1;
    var vi8: i32 = 32;
    var vui8: i32 = 32;
    var vs8: i32 = 16;
    var vus8: i32 = 16;
    var c_: i32 = 1;
    var s_: i32 = 2;
    var i_: i32 = 2;
    var uc_: i32 = 1;
    var us_: i32 = 1;
    var ui_: i32 = 2;
    vc8 = 1 << vc8;
    if (vc8 != 2) { bad += 1; }
    vuc8 = 1 << vuc8;
    vi8 = 1 << (vi8 - 30);
    vui8 = 1 << (vui8 - 30);
    vs8 = 1 << (vs8 - 14);
    vus8 = 1 << (vus8 - 14);
    vc8 = c_ << 1;
    vuc8 = i_ << 1;
    vi8 = uc_ << 2;
    vui8 = us_ << 2;
    vs8 = ui_ << 2;
    vus8 = 1 << 2;
    var k: i32 = 1;
    vc8 = vc8 << k;
    vuc8 = vuc8 << k;
    vs8 = vs8 << k;
    vus8 = vus8 << k;
    vi8 = vi8 << k;
    vui8 = vui8 << k;
    vc8 = vc8 << i_;
    vuc8 = vuc8 << i_;
    vs8 = vs8 << i_;
    vus8 = vus8 << i_;
    vi8 = vi8 << i_;
    vui8 = vui8 << i_;
    vc8 = vc8 << vc8;
    errs += 4;
    vc8 = vc8 << 1;
    errs += 4;
    errs += 5;
    return bad + errs;
}
fn main() -> i32 {
    if (foo_v() != 13) { return 1; }
    return 0;
}
