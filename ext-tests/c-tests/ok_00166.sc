// source: refs/c-testsuite/tests/single-exec/00166.c
// tags: portable c99 needs-libc needs-cpp
// review: ok
// run: 24680
// run: 342391
// run: 2386092
// run: 2386092
// c-note: the octal literal 01234567 is written 0o1234567; the two hex
// literals differ only in case
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn main() -> i32 { unsafe {
    var a: i32 = 24680;
    var b: i32 = 0o1234567;
    var c: i32 = 0x2468ac;
    var d: i32 = 0x2468AC;
    var r1: c_int = printf("%d\n", a);
    var r2: c_int = printf("%d\n", b);
    var r3: c_int = printf("%d\n", c);
    var r4: c_int = printf("%d\n", d);
    return 0;
} }