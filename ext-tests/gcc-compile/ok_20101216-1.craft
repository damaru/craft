// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20101216-1.c
// tags: portable c89 gcc-ext
// c-note: the implicit-int file-scope two52/w6 initializers become
// c-note: f64 consts (the C values truncate to int; the double values
// c-note: are kept). The anonymous struct inside the union becomes a
// c-note: named ieee_parts struct. __int32_t/__uint32_t are spelled
// c-note: i32/c_uint directly. Uninitialized y/z are zeroed; __kernel_sin
// c-note: is an extern "C" declaration; sin_pi falls off in C, so a
// c-note: return 0.0 is added. Union reads are inside unsafe.
struct ieee_parts {
    msw: c_uint,
    lsw: c_uint
}
union ieee_double_shape_type {
    value: f64,
    parts: ieee_parts
}
const two52: f64 = 4.50359962737049600000e+15;
const w6: f64 = -1.63092934096575273989e-03;
extern "C" {
    fn __kernel_sin() -> void;
}
fn sin_pi(x: f64) -> f64 {
    var y: f64 = 0.0;
    var z: f64 = 0.0;
    var n: i32 = 0;
    var ix: i32 = 0;
    var gh_u: ieee_double_shape_type = ieee_double_shape_type { value: 0.0 };
    var gl_u: ieee_double_shape_type = ieee_double_shape_type { value: 0.0 };
    gh_u.value = x;
    unsafe {
        ix = gh_u.parts.msw as i32;
    }
    if (ix < 1127219200) {
        z = y + two52;
    }
    gl_u.value = z;
    unsafe {
        n = gl_u.parts.lsw as i32;
    }
    n = n & 1;
    match (n) {
        0 => { __kernel_sin(); }
        default => { }
    }
    return 0.0;
}
