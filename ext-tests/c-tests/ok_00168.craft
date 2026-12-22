// source: refs/c-testsuite/tests/single-exec/00168.c
// tags: portable c89 needs-libc needs-cpp
// review: ok
// run: 1
// run: 2
// run: 6
// run: 24
// run: 120
// run: 720
// run: 5040
// run: 40320
// run: 362880
// run: 3628800
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn factorial(i: i32) -> i32 {
    if (i < 2) {
        return i;
    } else {
        return i * factorial(i - 1);
    }
}
fn main() -> i32 { unsafe {
    var count: i32 = 0;
    for (count = 1; count <= 10; count += 1) {
        var r: c_int = printf("%d\n", factorial(count));
    }
    return 0;
} }