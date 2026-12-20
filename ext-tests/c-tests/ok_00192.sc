// source: refs/c-testsuite/tests/single-exec/00192.c
// tags: portable c89 needs-libc needs-cpp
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
// c-note: for(;;) is while(true); Count++ is Count += 1
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn main() -> i32 { unsafe {
    var Count: i32 = 0;
    while (true) {
        Count += 1;
        var r: c_int = printf("%d\n", Count);
        if (Count >= 10) { break; }
    }
    return 0;
} }
