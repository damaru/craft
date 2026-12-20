// source: refs/c-testsuite/tests/single-exec/00158.c
// tags: portable c99 needs-libc needs-cpp
// review: ok
// run: 0
// run: 0
// run: 1
// run: 1
// run: 2
// run: 2
// run: 3
// run: 0
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn main() -> i32 { unsafe {
    var count: i32 = 0;
    for (count = 0; count < 4; count += 1) {
        var r1: c_int = printf("%d\n", count);
        match (count) {
            1 => {
                var r2: c_int = printf("%d\n", 1);
            }
            2 => {
                var r3: c_int = printf("%d\n", 2);
            }
            default => {
                var r4: c_int = printf("%d\n", 0);
            }
        }
    }
    return 0;
} }