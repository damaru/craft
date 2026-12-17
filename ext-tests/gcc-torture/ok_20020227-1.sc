// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020227-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __complex__ float is not a SafeC type; the test only stores the
// c-note: real value 1 and compares it with 1, so the field becomes f32.
// c-note: The packed attribute is dropped; field access through the raw
// c-note: pointer is inside unsafe.
use libc = cinclude("stdlib.h");
struct X { c: c_char, f: f32 }
fn f2(y: ptr X) -> void {
    unsafe {
        if ((*y).f != 1.0 || (*y).c != 42 as c_char) {
            libc.abort();
        }
    }
}
fn f1() -> void {
    var s: X = X { c: 0 as c_char, f: 0.0 };
    unsafe {
        s.f = 1.0;
        s.c = 42 as c_char;
    }
    f2((&s) as ptr X);
}
fn main() -> i32 {
    f1();
    libc.exit(0);
    return 0;
}
