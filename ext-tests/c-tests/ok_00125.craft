// source: refs/c-testsuite/tests/single-exec/00125.c
// tags: portable c89 needs-libc needs-cpp
// review: ok
// run: hello world
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn main() -> i32 { unsafe {
    var r: c_int = printf("hello world\n");
    return 0;
} }