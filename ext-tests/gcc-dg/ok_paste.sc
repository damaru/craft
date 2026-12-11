// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/paste.c
// tags: portable needs-cpp c99
// c-note: dg-do compile (-traditional-cpp); #define A(name) X/**/name
// c-note: and #define B(name) void A(Y/**/name)() { A(name)(); } are
// c-note: resolved by hand: the /**/ comments are eliminated so the
// c-note: tokens paste textually, hence B(hello) expands to
// c-note: void XYhello() { Xhello(); } which is written out directly.
// c-note: The printf format literal is bound in a named const for
// c-note: raw_ptr (E306).
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
const msg: str = "hello world\n";
fn Xhello() -> void {
    var r: c_int = printf(raw_ptr(msg) as ptr const c_char);
    return;
}
fn XYhello() -> void {
    Xhello();
    return;
}
fn main() -> i32 {
    XYhello();
    return 0;
}
