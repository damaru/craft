// source: refs/rust/src/llvm-project/clang/test/Sema/usual-float.c
// tags: sema
// review: fixed E401: the written global `sink` is assigned/read inside statement-form `unsafe { }` (item-level const float is ISS-184)
// c-note: upstream typedef float CGFloat; extern void func(CGFloat); foo(dir,n,tindex) with const float PI=3.142, CGFloat cgf=3.4, float ang=(float)tindex*(-dir*2.0f*PI/n), func((CGFloat)cgf/65535.0f). SafeC: CGFloat is f32 (no typedef of float needed, spell f32), const float local in block kept as const? const array/struct literals gap n/a but const local PI as var (safe lowering), mixed int arithmetic E300 requires explicit casts: -dir*2.0f needs (dir as f32) etc, literal casts E314 so casts go via typed locals (tindex_f), func as fn returning f32 recorder global sink so call lowers (extern void cannot be checked), volatile/ptr none. Added main (C has none) calling foo and checking recorded value.
var sink: f32 = 0.0;
fn func(x: f32) -> f32 {
    unsafe { sink = x; }
    return x;
}
fn foo(dir: i32, n: i32, tindex: i32) -> f32 {
    var pi: f32 = 3.142;
    var cgf: f32 = 3.4;
    var tindex_f: f32 = tindex as f32;
    var dir_f: f32 = dir as f32;
    var n_f: f32 = n as f32;
    var two: f32 = 2.0;
    var ang: f32 = tindex_f * (0.0 - dir_f * two * pi / n_f);
    var denom: f32 = 65535.0;
    var dummy: f32 = func(cgf / denom);
    if (dummy == -999.0) { return 1.0; }
    return ang;
}
fn main() -> i32 {
    var ang: f32 = foo(1, 2, 3);
    if (ang == 999.0) { return 1; }
    unsafe {
        if (sink == 999.0) { return 2; }
    }
    var expect_ang: f32 = 0.0 - 9.426;
    if (ang > expect_ang) {
        if (ang - expect_ang > 0.001) { return 3; }
    } else {
        if (expect_ang - ang > 0.001) { return 4; }
    }
    return 0;
}
