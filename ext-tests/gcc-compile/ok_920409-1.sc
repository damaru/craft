// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920409-1.c
// tags: portable c89
// c-note: The uninitialised y becomes 0. The discarded ternary
// c-note: expression is sequenced through a temporary assigned back
// c-note: to y; the comparison is against (y as f64) as in C.
fn x() -> void {
    var y: i32 = 0;
    var t: i32 = 0;
    if ((y as f64) > 0.0) {
        t = y;
    } else {
        t = y - 1;
    }
    y = t;
}
