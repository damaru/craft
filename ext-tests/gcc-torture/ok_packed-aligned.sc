// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/packed-aligned.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the packed/aligned attributes on struct c are dropped
// c-note: (the struct has one double field and only values are
// c-note: compared); struct c becomes C_s and the globals
// c-note: g_expect/e become var globals accessed in unsafe.
struct C_s {
    a: f64
}
var g_expect: f64 = 32.25;
var e_g: C_s = C_s { a: 64.25 };
extern "C" {
    fn abort() -> void;
}
fn f(x: c_uint, y: C_s) -> void {
    var gv: f64 = 0.0;
    unsafe {
        gv = g_expect;
    }
    if (x != (0 as c_uint)) {
        abort();
    }
    if (y.a != gv) {
        abort();
    }
}
fn main() -> i32 {
    var d: C_s = C_s { a: 32.25 };
    f(0 as c_uint, d);
    unsafe {
        g_expect = 64.25;
    }
    var ev: C_s = C_s { a: 0.0 };
    unsafe {
        ev = e_g;
    }
    f(0 as c_uint, ev);
    return 0;
}
