// source: refs/c-testsuite/tests/single-exec/00161.c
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
// c-note: the do-while becomes while(true) with the condition test at the
// end of the body
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn main() -> i32 { unsafe {
    var a: i32 = 1;
    var p: i32 = 0;
    var t: i32 = 0;
    while (true) {
        var r: c_int = printf("%d\n", a);
        t = a;
        a = t + p;
        p = t;
        if (!(a < 100)) { break; }
    }
    return 0;
} }