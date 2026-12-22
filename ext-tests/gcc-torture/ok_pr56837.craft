// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr56837.c
// tags: portable c99 needs-libc gcc-ext
// c-note: __attribute__((noinline, noclone)) is dropped. _Complex int
// c-note: is represented as a struct pair (re, im); assigning -1 sets
// c-note: re to -1 and im to 0, and the comparison checks both parts.
// c-note: global a is renamed ga_cx; writes/reads are inside unsafe.
struct Cx_i { re: i32, im: i32 }
var ga_cx: [1024]Cx_i = [Cx_i { re: 0, im: 0 }, ..];
extern "C" {
    fn abort() -> void;
}
fn foo() -> void {
    unsafe {
        for (var i: i32 = 0; i < 1024; i += 1) {
            ga_cx[i as usize] = Cx_i { re: -1, im: 0 };
        }
    }
}
fn main() -> i32 {
    foo();
    for (var i: i32 = 0; i < 1024; i += 1) {
        var cv: Cx_i = Cx_i { re: 0, im: 0 };
        unsafe {
            cv = ga_cx[i as usize];
        }
        if (cv.re != -1 || cv.im != 0) {
            abort();
        }
    }
    return 0;
}
