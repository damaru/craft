// source: refs/c-testsuite/tests/single-exec/00178.c
// tags: portable c89 needs-libc needs-cpp
// review: fixed source path (.sc -> .c) and sizeof(!a) now uses the C int type
// run: 1
// run: 4
// run: 8
// run: 4
// c-note: sizeof takes a type, so sizeof(a) is sizeof(c_char), sizeof(b)
// is sizeof(i32) and sizeof(c) is sizeof(f64); C's !a has type int, so the
// predicate type is written sizeof(i32) (SafeC's ! yields bool, one byte);
// the usize results are cast with as i32 for the variadic printf; the
// uninitialised double c is zero-filled, and the f64 literal is written 0.0
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn main() -> i32 { unsafe {
    var a: c_char = 0;
    var b: i32 = 0;
    var c: f64 = 0.0;
    var r1: c_int = printf("%d\n", sizeof(c_char) as i32);
    var r2: c_int = printf("%d\n", sizeof(i32) as i32);
    var r3: c_int = printf("%d\n", sizeof(f64) as i32);
    var r4: c_int = printf("%d\n", sizeof(i32) as i32);
    return 0;
} }
