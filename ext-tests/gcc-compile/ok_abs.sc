// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/abs.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_abs is rewritten as an explicit conditional
// c-note: (incidental builtin). 0x80000000 is composed as
// c-note: 0 - 2147483647 - 1 to avoid the E313 literal limit.
// c-note: K&R definitions normalized; printf via cinclude stdio.h.
use io = cinclude("stdio.h");
fn foo(a: i32) -> i32 {
    if (a < 0) {
        return 0 - a;
    }
    return a;
}
fn main() -> i32 {
    var neg: i32 = 0 - 2147483647 - 1;
    io.printf("%d %d\n", foo(neg) as c_int, foo(12) as c_int);
    return 0;
}
