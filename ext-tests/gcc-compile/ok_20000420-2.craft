// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20000420-2.c
// tags: portable c89
// c-note: the extern declarations of a and b form an extern block; the
// c-note: nested call b(a()) sequences through the local t.
struct x {
    a: i32,
    b: i32,
    c: i32
}
extern "C" {
    fn a() -> x;
    fn b(v: x) -> void;
}
fn foo() -> void {
    var t: x = a();
    b(t);
}
