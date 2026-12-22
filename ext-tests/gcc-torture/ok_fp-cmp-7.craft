// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/fp-cmp-7.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_inf() becomes the expression 1.0 / 0.0. link_error stays an
// c-note: extern declaration as in the C source.
extern "C" {
    fn link_error() -> void;
}
fn foo(x: f64) -> void {
    if (x > (1.0 / 0.0)) {
        link_error();
    }
}
fn main() -> i32 {
    foo(1.0);
    return 0;
}
