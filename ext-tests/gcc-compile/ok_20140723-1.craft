// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20140723-1.c
// tags: portable c89
// c-note: the ternary is sequenced through a local f64 result.
fn f(a: f64, b: f64, c: i32, d: i32) -> f64 {
    var r: f64 = if ((c > 10) && (d > 20)) { a } else { b };
    return r;
}
