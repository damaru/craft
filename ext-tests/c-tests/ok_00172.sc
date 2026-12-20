// source: refs/c-testsuite/tests/single-exec/00172.c
// tags: portable c89 needs-libc needs-cpp
// review: ok
// run: 12
// run: 34
// run: 0
// run: 1
// run: 1
// run: 0
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn main() -> i32 { unsafe {
    var a: i32 = 0;
    var b: i32 = 0;
    var d: ptr i32 = null;
    var e: ptr i32 = null;
    d = (&a) as ptr i32;
    e = (&b) as ptr i32;
    a = 12;
    b = 34;
    var r1: c_int = printf("%d\n", *d);
    var r2: c_int = printf("%d\n", *e);
    var r3: c_int = printf("%d\n", (d == e) as i32);
    var r4: c_int = printf("%d\n", (d != e) as i32);
    d = e;
    var r5: c_int = printf("%d\n", (d == e) as i32);
    var r6: c_int = printf("%d\n", (d != e) as i32);
    return 0;
} }