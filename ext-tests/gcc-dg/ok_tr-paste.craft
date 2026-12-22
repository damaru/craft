// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/tr-paste.c
// tags: portable needs-cpp c99
// run: hello world
// c-note: -traditional-cpp comment-as-separator token pasting (X/**/name) resolved by hand: A(hello) expands to Xhello; B(hello) expands to a void XYhello() wrapper calling Xhello(). printf declared as a hand-written variadic extern; the C file uses it without <stdio.h>.
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn Xhello() -> void {
    const msg: str = "hello world\n";
    printf(raw_ptr(msg) as ptr const c_char);
}
fn XYhello() -> void {
    Xhello();
}
fn main() -> i32 {
    XYhello();
    return 0;
}
