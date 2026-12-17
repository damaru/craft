// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920829-1.c
// tags: portable c89
// c-note: y is uninitialised in C and zero-initialised here.
fn f(x: f64) -> void {
    var y: f64 = 0.0;
    y = x / 0.5;
    if (y < 0.1) {
        y = 1.0;
    }
}
