// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20031220-2.c
// tags: portable c89 needs-libc
// c-note: dg -std=gnu89 line dropped (compile option, no meaning here).
// c-note: typedefs __int32_t/__uint32_t spelled i32/c_uint; the union
// c-note: type shape named ieee_float_shape_type. The do-while(0) union
// c-note: access idiom is a plain block; the union word read is in
// c-note: unsafe. static const float scalars kept as const items.
// c-note: hex bit-pattern constants kept; jx>=0x80000000 corners are
// c-note: unreachable for the comparisons as written.
extern "C" {
    fn fabsf(x: f32) -> f32;
    fn expm1f(x: f32) -> f32;
    fn __ieee754_expf(x: f32) -> f32;
}
union ieee_float_shape_type {
    value: f32,
    word: c_uint
}
const one: f32 = 1.0;
const shuge: f32 = 1.0e37;
fn __ieee754_sinhf(x: f32) -> f32 {
    var t: f32 = 0.0;
    var w: f32 = 0.0;
    var h: f32 = 0.0;
    var ix: i32 = 0;
    var jx: i32 = 0;
    var gf_u: ieee_float_shape_type = ieee_float_shape_type { value: 0.0, word: 0 };
    gf_u.value = x;
    unsafe {
        jx = gf_u.word as i32;
    }
    ix = jx & 0x7fffffff;
    if (ix >= 0x7f800000) {
        return x + x;
    }
    h = 0.5;
    if (jx < 0) {
        h = -h;
    }
    if (ix < 0x41b00000) {
        if (ix < 0x31800000) {
            if (shuge + x > one) {
                return x;
            }
        }
        t = expm1f(fabsf(x));
        if (ix < 0x3f800000) {
            return h * (2.0 * t - t * t / (t + one));
        }
        return h * (t + t / (t + one));
    }
    if (ix < 0x42b17180) {
        return h * __ieee754_expf(fabsf(x));
    }
    if (ix <= 0x42b2d4fc) {
        w = __ieee754_expf(0.5 * fabsf(x));
        t = h * w;
        return t * w;
    }
    return x * shuge;
}
