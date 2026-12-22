// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/iftrap-2.c
// tags: portable c89 gcc-ext
// c-note: bar and __builtin_trap are declared extern "C"; __builtin_trap
// c-note: stays a call to the gcc builtin in the emitted C.
extern "C" {
    fn bar() -> void;
    fn __builtin_trap() -> void;
}
fn foo(p: i32, q: i32) -> void {
    if (p != 0) {
        if (q != 0) {
            __builtin_trap();
        }
    } else {
        bar();
    }
}
