// source: refs/c-testsuite/tests/single-exec/00171.c
// tags: portable c89 needs-libc needs-cpp
// review: ok
// run: 42
// run: b is not NULL
// run: c is NULL
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn main() -> i32 { unsafe {
    var a: i32 = 0;
    var b: ptr i32 = null;
    var c: ptr i32 = null;
    a = 42;
    b = (&a) as ptr i32;
    c = null;
    var r1: c_int = printf("%d\n", *b);
    if (b == null) {
        var r2: c_int = printf("b is NULL\n");
    } else {
        var r3: c_int = printf("b is not NULL\n");
    }
    if (c == null) {
        var r4: c_int = printf("c is NULL\n");
    } else {
        var r5: c_int = printf("c is not NULL\n");
    }
    return 0;
} }