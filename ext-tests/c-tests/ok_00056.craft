// source: refs/c-testsuite/tests/single-exec/00056.c
// tags: portable c99 needs-libc needs-cpp
// review: ok
// run: 42
// run: 64
// run: 12, 34
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn main() -> i32 { unsafe {
    var a: i32 = 0;
    a = 42;
    var r1: c_int = printf("%d\n", a);
    var b: i32 = 64;
    var r2: c_int = printf("%d\n", b);
    var c: i32 = 12;
    var d: i32 = 34;
    var r3: c_int = printf("%d, %d\n", c, d);
    return 0;
} }
