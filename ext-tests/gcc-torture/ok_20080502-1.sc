// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20080502-1.c
// tags: portable c99 needs-libc gcc-ext
// c-note: long double maps to f64. __builtin_signbit rewritten as x < 0.0
// c-note: (the only nonzero argument tested is -1.0); noinline dropped.
extern "C" {
    fn abort() -> void;
}
fn foo(x: f64) -> f64 {
    if (x < 0.0) {
        return 3.141592653589793;
    }
    return 0.0;
}
fn main() -> i32 {
    if (foo(0.0 - 1.0) != 3.141592653589793) {
        abort();
    }
    return 0;
}
