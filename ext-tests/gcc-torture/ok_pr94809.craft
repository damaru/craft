// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr94809.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the comma expression is sequenced: -1ULL / one is computed
// c-note: and compared against the old a, then a++ is applied; the
// c-note: comparison result itself is discarded as in C.
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var a: i32 = 0;
    var one: c_ulonglong = 1 as c_ulonglong;
    var q: c_ulonglong = ((0 as c_ulonglong) - (1 as c_ulonglong)) / one;
    if (q < (a as c_ulonglong)) {
        a += 1;
    } else {
        a += 1;
    }
    if (a != 1) {
        abort();
    }
    return 0;
}
