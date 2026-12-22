// source: refs/c-testsuite/tests/single-exec/00157.c
// tags: portable c99 needs-libc needs-cpp
// review: ok
// run: 1
// run: 4
// run: 9
// run: 16
// run: 25
// run: 36
// run: 49
// run: 64
// run: 81
// run: 100
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn main() -> i32 { unsafe {
    var count: i32 = 0;
    var array: [10]i32 = [0, ..];
    for (count = 1; count <= 10; count += 1) {
        array[count - 1] = count * count;
    }
    for (count = 0; count < 10; count += 1) {
        var r: c_int = printf("%d\n", array[count]);
    }
    return 0;
} }