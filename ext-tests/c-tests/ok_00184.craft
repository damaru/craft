// source: refs/c-testsuite/tests/single-exec/00184.c
// tags: portable c89 needs-libc needs-cpp
// review: ok
// run: 1 1
// run: 2 2
// c-note: sizeof takes a type, so sizeof(char) is sizeof(c_char) and the
// sizeof(a) of the char a is also sizeof(c_char); sizeof(short) and the
// sizeof(b) of the short b are sizeof(c_short); the usize results are
// cast with as i32 for the variadic printf
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn main() -> i32 { unsafe {
    var a: c_char = 0;
    var b: c_short = 0;
    var r1: c_int = printf("%d %d\n", sizeof(c_char) as i32, sizeof(c_char) as i32);
    var r2: c_int = printf("%d %d\n", sizeof(c_short) as i32, sizeof(c_short) as i32);
    return 0;
} }
