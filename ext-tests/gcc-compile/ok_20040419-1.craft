// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20040419-1.c
// tags: portable c89
// c-note: C precedence (d0>0) == (d1>0) sequenced through bool temps,
// c-note: result converted back to int 0/1.
fn f(d0: f64, d1: f64) -> i32 {
    var a: bool = d0 > 0.0;
    var b: bool = d1 > 0.0;
    if (a == b) {
        return 1;
    }
    return 0;
}
