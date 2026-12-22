// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/iftrap-3.c
// tags: portable c89 gcc-ext
// c-note: __builtin_trap is declared extern "C"; float/double map to f32/f64.
extern "C" {
    fn __builtin_trap() -> void;
}
fn f1(x: f32, y: f32) -> void {
    if (x == y) {
        __builtin_trap();
    }
}
fn f2(x: f64, y: f64) -> void {
    if (x == y) {
        __builtin_trap();
    }
}
