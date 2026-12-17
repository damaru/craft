// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20000605-1.c
// tags: portable c89
// c-note: typedef void foo has no SafeC form and is dropped (bar is
// c-note: declared as returning void directly). volatile on f is
// c-note: dropped. x falls off the end in C; a return 0 is added.
extern "C" {
    fn bar() -> void;
    fn f() -> void;
}
fn baz() -> void {
    bar();
}
fn x() -> i32 {
    f();
    return 0;
}
