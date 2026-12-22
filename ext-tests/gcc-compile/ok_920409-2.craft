// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920409-2.c
// tags: portable c89 gcc-ext
// c-note: dg -std=gnu89 line dropped. The undeclared t/y become
// c-note: extern "C" declarations (implicit int return). The
// c-note: uninitialised x1/x2 become 0 and (long)(x1-x2) is computed
// c-note: once into a temporary. The nested ternary is sequenced
// c-note: with if/else. Falling off the end becomes return 0.0.
extern "C" {
    fn t(v: f64) -> f64;
    fn y(a: i32, b: i32) -> f64;
}
fn x() -> f64 {
    var x1: i32 = 0;
    var x2: i32 = 0;
    var v: f64 = 0.0;
    var diff: c_long = (x1 - x2) as c_long;
    if (diff < 1) {
        return -1.0;
    }
    v = t(v);
    var arg2: i32 = 0;
    if (v > 0.0) {
        arg2 = v as i32;
    } else {
        arg2 = (v as i32) - 1;
    }
    v = y(1, arg2);
    return 0.0;
}
