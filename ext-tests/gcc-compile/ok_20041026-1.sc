// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20041026-1.c
// tags: portable c89 gcc-ext
// c-note: __builtin_isgreater(x, y) is rewritten as x > y; long
// c-note: double maps to f64 (no wider float type in SafeC).
fn foo(x: f64, y: f64) -> i32 {
    if (x > y) {
        return 1;
    }
    return 0;
}
