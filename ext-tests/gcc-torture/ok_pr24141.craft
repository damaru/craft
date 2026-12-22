// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr24141.c
// tags: portable c89 needs-libc
// c-note: the var global i is written and read only inside unsafe.
extern "C" {
    fn abort() -> void;
}
var i: i32 = 0;
fn g() -> void {
    unsafe {
        i = 1;
    }
}
fn f(a: i32, b: i32) -> void {
    var c: i32 = 0;
    if (a == 0) {
        c = 1;
    }
    if (c != 0) {
        return;
    }
    if (c == 1) {
        c = 0;
    }
    if (b == 0) {
        c = 1;
    }
    if (c != 0) {
        g();
    }
}
fn main() -> i32 {
    f(1, 0);
    unsafe {
        if (i != 1) {
            abort();
        }
    }
    return 0;
}
