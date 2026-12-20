// source: refs/c-testsuite/tests/single-exec/00177.c
// tags: portable c89 needs-libc needs-cpp
// review: ok
// run: 1
// run: 8
// run: 64
// run: 1
// run: 14
// run: 16
// run: 64
// run: test @
// c-note: SafeC has no octal escapes, so \1, \10 and \100 are written
// \x01, \x08 and \x40, the same bytes; the char results are cast with as
// for the variadic printf
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn main() -> i32 { unsafe {
    var r1: c_int = printf("%d\n", '\x01' as i32);
    var r2: c_int = printf("%d\n", '\x08' as i32);
    var r3: c_int = printf("%d\n", '\x40' as i32);
    var r4: c_int = printf("%d\n", '\x01' as i32);
    var r5: c_int = printf("%d\n", '\x0e' as i32);
    var r6: c_int = printf("%d\n", '\x10' as i32);
    var r7: c_int = printf("%d\n", '\x40' as i32);
    var r8: c_int = printf("test \x40\n");
    return 0;
} }