// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr82879.c
// tags: portable c89 gcc-ext
// c-note: the cold attribute on fn1 is dropped; it has no SafeC spelling.
var a: i32 = 0;
var b: i32 = 0;
fn fn1() -> void {
    unsafe {
        while (true) {
            while (a != 0) {
            }
        }
    }
}
fn fn2() -> void {
    unsafe {
        if (b != 0) {
            fn1();
        }
    }
}
