// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20041007-1.c
// tags: portable c89 gcc-ext
// c-note: __attribute__((noreturn)) on baz is dropped; the switch
// c-note: with only a default arm becomes a match with one arm.
extern "C" {
    fn bar() -> i32;
    fn baz() -> void;
}
fn foo() -> void {
    while (bar() != 0) {
        match (1) {
            default => { baz(); }
        }
    }
}
