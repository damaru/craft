// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20011130-1.c
// tags: portable c89
// c-note: the extern array x[] becomes a var global [1]S; its address is
// c-note: formed inside unsafe in foo. bar is an extern "C" declaration.
struct S {
    i: i32
}
var x: [1]S = [S {}];
extern "C" {
    fn bar(s: ptr const S) -> ptr c_char;
}
fn foo() -> void {
    var xp: ptr S = null;
    unsafe {
        xp = (&x[0]) as ptr S;
    }
    bar(xp);
}
