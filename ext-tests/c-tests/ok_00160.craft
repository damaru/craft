// source: refs/c-testsuite/tests/single-exec/00160.c
// tags: portable c99 needs-libc needs-cpp
// review: ok
// run: 1
// run: 1
// run: 2
// run: 3
// run: 5
// run: 8
// run: 13
// run: 21
// run: 34
// run: 55
// run: 89
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn main() -> i32 { unsafe {
    var a: i32 = 1;
    var p: i32 = 0;
    var t: i32 = 0;
    while (a < 100) {
        var r: c_int = printf("%d\n", a);
        t = a;
        a = t + p;
        p = t;
    }
    return 0;
} }