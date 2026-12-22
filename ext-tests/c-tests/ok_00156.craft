// source: refs/c-testsuite/tests/single-exec/00156.c
// tags: portable c99 needs-libc needs-cpp
// review: ok
// run: 1
// run: 2
// run: 3
// run: 4
// run: 5
// run: 6
// run: 7
// run: 8
// run: 9
// run: 10
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn main() -> i32 { unsafe {
    var count: i32 = 0;
    for (count = 1; count <= 10; count += 1) {
        var r: c_int = printf("%d\n", count);
    }
    return 0;
} }