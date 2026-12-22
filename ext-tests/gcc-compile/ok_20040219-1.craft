// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20040219-1.c
// tags: portable c89 gcc-ext
// c-note: __builtin_isgreater(0., 0.) rewritten as the plain float
// c-note: comparison it denotes; bool result converted to double.
fn foo() -> f64 {
    if (0.0 > 0.0) {
        return 1.0;
    }
    return 0.0;
}
