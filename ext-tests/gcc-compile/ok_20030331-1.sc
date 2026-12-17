// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20030331-1.c
// tags: portable c89 needs-libc
extern "C" {
    fn bar() -> void;
}
fn foo(a: i32, b: i32, c: i32, d: i32, e: i32) -> void {
    if (a != 0) {
        bar();
    }
    if ((b != 0) && (c != 0)) {
    }
    if ((d != 0) && (e != 0)) {
    }
}
