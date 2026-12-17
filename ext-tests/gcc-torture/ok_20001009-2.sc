// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20001009-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the inline asm(""::"r"(c)) has no SafeC equivalent and is dropped
// c-note: (it only constrains register allocation). Reading/writing global b
// c-note: is inside unsafe. (signed char)a converts through c_schar and back.
// c-note: b is var global; while (b != 0) replaces for (; b; b--) with b -= 1.
extern "C" {
    fn abort() -> void;
}
var b: i32 = 1;
fn foo() -> i32 {
    var a: i32 = 0;
    var c: i32 = 0;
    unsafe {
        a = 0xff;
        while (b != 0) {
            c = 1;
            c = (a as c_schar) as i32;
            b -= 1;
        }
    }
    if (c != -1) {
        abort();
    }
    return c;
}
fn main() -> i32 {
    foo();
    return 0;
}
