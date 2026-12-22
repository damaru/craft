// source: refs/c-testsuite/tests/single-exec/00131.c
// tags: portable c99 needs-libc needs-cpp
// review: ok
// run: Hello
// run: Hello
// run: Hello
// run: Hello
// run: Hello
// c-note: the C99 // comment swallows sayhello(); on the same line, so the
// fifth printf is the fourth statement of the line and the calls are five
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn main() -> i32 { unsafe {
    var r1: c_int = printf("Hello\n");
    var r2: c_int = printf("Hello\n");
    var r3: c_int = printf("Hello\n");
    var r4: c_int = printf("Hello\n");
    var r5: c_int = printf("Hello\n");
    return 0;
} }