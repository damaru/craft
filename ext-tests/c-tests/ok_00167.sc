// source: refs/c-testsuite/tests/single-exec/00167.c
// tags: portable c99 needs-libc needs-cpp
// review: ok
// run: a is true
// run: b is false
// c-note: if (a) and if (b) are written as != 0 comparisons
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn main() -> i32 { unsafe {
    var a: i32 = 1;
    if (a != 0) {
        var r1: c_int = printf("a is true\n");
    } else {
        var r2: c_int = printf("a is false\n");
    }
    var b: i32 = 0;
    if (b != 0) {
        var r3: c_int = printf("b is true\n");
    } else {
        var r4: c_int = printf("b is false\n");
    }
    return 0;
} }