// source: refs/c-testsuite/tests/single-exec/00183.c
// tags: portable c89 needs-libc needs-cpp
// review: ok
// run: 0
// run: 1
// run: 4
// run: 9
// run: 16
// run: 15
// run: 18
// run: 21
// run: 24
// run: 27
// c-note: the ternary is an if expression; Count++ is Count += 1
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn main() -> i32 { unsafe {
    var Count: i32 = 0;
    for (Count = 0; Count < 10; Count += 1) {
        var v: i32 = if (Count < 5) { Count * Count } else { Count * 3 };
        var r: c_int = printf("%d\n", v);
    }
    return 0;
} }
