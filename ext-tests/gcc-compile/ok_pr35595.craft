// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr35595.c
// tags: portable c89 needs-cpp
// c-note: the dg-require-effective-target line is dropped. The
// c-note: do { ... } while (0) union pun blocks run once and become plain
// c-note: blocks; union reads are inside unsafe. The float constants are
// c-note: folded (two23 is exact, pi is the f32 value). sin_pif falls off
// c-note: the end in C; a return 0.0 is added.
union ieee_float_shape_type { value: f32, word: i32 }
const two23: f32 = 8388608.0;
const pi_f: f32 = 3.1415927;
const zero_f: f32 = 0.0;
extern "C" {
    fn __kernel_sinf(x: f32, y: f32, i: i32) -> f32;
}
fn sin_pif(x: f32) -> f32 {
    var y: f32 = 0.0;
    var z: f32 = 0.0;
    var n: i32 = 0;
    var ix: i32 = 0;
    unsafe {
        var gf_u: ieee_float_shape_type = ieee_float_shape_type { value: 0.0 };
        ix = gf_u.word;
    }
    if (z == y) {
        if (ix < 0x4b800000) {
            if (ix < 0x4b000000) { z = y + two23; }
            unsafe {
                var gf2: ieee_float_shape_type = ieee_float_shape_type { value: 0.0 };
                gf2.value = z;
                n = gf2.word;
            }
        }
    }
    if (n == 0) { y = __kernel_sinf(pi_f * y, zero_f, 0); }
    return 0.0;
}
fn __ieee754_lgammaf_r(x: f32, signgamp: ptr i32) -> f32 {
    var t: f32 = 0.0;
    var hx: i32 = 0;
    unsafe {
        var gf_u: ieee_float_shape_type = ieee_float_shape_type { value: 0.0 };
        hx = gf_u.word;
    }
    if (hx < 0) { t = sin_pif(x); }
    return 0.0;
}
