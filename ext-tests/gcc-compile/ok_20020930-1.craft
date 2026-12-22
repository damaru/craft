// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20020930-1.c
// tags: portable c89
// c-note: the anonymous union is named and moved to file scope; the
// c-note: union read is inside unsafe.
union exp_u {
    value: f32,
    word: c_uint,
}
fn expm1f(x: f32) -> f32 {
    var sf_u: exp_u = exp_u { value: 0.0 };
    var w: c_uint = (x as c_uint) * (2 as c_uint);
    unsafe {
        sf_u.word = w;
    }
    var v: f32 = 0.0;
    unsafe {
        v = sf_u.value;
    }
    return x + v;
}
