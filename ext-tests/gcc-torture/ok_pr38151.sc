// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr38151.c
// tags: portable c99 needs-libc gcc-ext
// c-note: _Complex int is a struct pair (re, im) compared
// c-note: componentwise; __attribute__((aligned)) empty struct field
// c-note: c is dropped (it is never used). The variadic
// c-note: check2848va is concretized to the one struct argument main
// c-note: passes (__builtin_va_start/__builtin_va_arg have no SafeC
// c-note: equivalent). The large c_uint value is composed through a
// c-note: u32 local (E313). Global reads/writes are in unsafe.
extern "C" {
    fn abort() -> void;
}
struct Cx_i {
    re: i32,
    im: i32
}
struct S2848_s {
    a: c_uint,
    b: Cx_i
}
var s2848: S2848_s = S2848_s { a: 0, b: Cx_i { re: 0, im: 0 } };
var fails: i32 = 0;
fn check2848va(arg: S2848_s) -> void {
    var ga: c_uint = 0;
    unsafe {
        ga = s2848.a;
        if (ga != arg.a) {
            fails += 1;
        }
        if (s2848.b.re != arg.b.re || s2848.b.im != arg.b.im) {
            fails += 1;
        }
    }
}
fn main() -> i32 {
    const big: u32 = 4027477739;
    unsafe {
        s2848.a = big as c_uint;
        s2848.b = Cx_i { re: 723419448, im: 0 - 218144346 };
        check2848va(s2848);
        if (fails != 0) {
            abort();
        }
    }
    return 0;
}
