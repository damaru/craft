// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/sra-1.c
// tags: portable c99 gcc-ext
// c-note: extern prototypes become one extern "C" block.
// c-note: _Complex double is a struct pair (re, im) with
// c-note: __real__/__imag__ spelled as the two fields, which
// c-note: is all this test uses. Union field reads/writes are
// c-note: inside unsafe.
struct sim_struct {
    x: i32
}
struct cmplx_d {
    re: f64,
    im: f64
}
struct sim_cmplx {
    c: cmplx_d
}
union sim_union {
    i: i32,
    d: f32
}
extern "C" {
    fn get_x() -> sim_struct;
    fn get_sc() -> sim_cmplx;
    fn get_y() -> sim_union;
    fn get_int() -> i32;
}
fn foo() -> sim_struct {
    var simple: sim_struct = sim_struct {};
    simple = get_x();
    if ((simple.x % 2) != 0) {
        simple.x = 39;
    } else {
        simple.x = (simple.x - 8);
    }
    return simple;
}
fn foo_c() -> cmplx_d {
    var simple: sim_cmplx = sim_cmplx {};
    simple = get_sc();
    var re: f64 = 0.0;
    unsafe {
        re = simple.c.re;
    }
    if (re > 200.3) {
        unsafe {
            simple.c.im = (simple.c.im - 2.4);
        }
    }
    return simple.c;
}
fn bar() -> sim_union {
    var simple: sim_union = sim_union { i: 0 };
    simple = get_y();
    var dv: f32 = 0.0;
    unsafe {
        dv = simple.d;
    }
    if (dv > (8.2 as f32)) {
        unsafe {
            simple.i = 300;
        }
    }
    var out: sim_union = sim_union { i: 0 };
    unsafe {
        out = simple;
    }
    return out;
}
fn bar_i() -> i32 {
    var simple: sim_union = sim_union { i: 0 };
    simple = get_y();
    var dv2: f32 = 0.0;
    unsafe {
        dv2 = simple.d;
    }
    if (dv2 > (8.2 as f32)) {
        unsafe {
            simple.i = get_int();
        }
    }
    var iv: i32 = 0;
    unsafe {
        iv = simple.i;
    }
    return iv;
}