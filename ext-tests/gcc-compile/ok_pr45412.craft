// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr45412.c
// tags: portable c89
// c-note: the unused local np = &n is dropped. j is a var global read
// c-note: inside unsafe for each test, as in C.
extern "C" {
    fn baz(a: c_int, b: c_int, c: c_int) -> void;
}
var j: i32 = 0;
fn bar() -> i32 {
    var n: i32 = 0;
    var jv: i32 = 0;
    unsafe {
        jv = j;
    }
    if (jv != 0) {
        baz(0, 0, 0);
    }
    unsafe {
        jv = j;
    }
    if (jv != 0) {
        baz(0, 0, 0);
    }
    return n;
}
fn foo() -> void {
    bar();
    bar();
}
