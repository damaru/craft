// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/941113-1.c
// tags: portable c89
// c-note: typedef void foo(void) becomes a fn type alias; the const
// c-note: on foo* is dropped. K&R-style f has i32 x; g is an implicit
// c-note: declaration normalised to extern. Calling (*v)() is inside
// c-note: unsafe. The implicit-int return gains a return 0.
type foo = () -> void;
extern "C" {
    fn g(x: i32) -> i32;
}
fn f(x: i32) -> i32 {
    if (x != 0) {
        var v: ptr foo = null;
        unsafe {
            (*v)();
        }
    } else {
        g(0);
    }
    return 0;
}
