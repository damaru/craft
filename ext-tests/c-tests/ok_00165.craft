// source: refs/c-testsuite/tests/single-exec/00165.c
// tags: portable c99 needs-libc needs-cpp
// review: ok
// run: 12
// run: 12, 24, 36
// c-note: FRED becomes a const and the function-like macro BLOGGS(x) a fn
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
const FRED: i32 = 12;
fn BLOGGS(x: i32) -> i32 {
    return 12 * x;
}
fn main() -> i32 { unsafe {
    var r1: c_int = printf("%d\n", FRED);
    var r2: c_int = printf("%d, %d, %d\n", BLOGGS(1), BLOGGS(2), BLOGGS(3));
    return 0;
} }