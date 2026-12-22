// source: refs/c-testsuite/tests/single-exec/00180.c
// tags: portable c89 needs-libc needs-cpp
// review: ok
// run: bcdef
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
    fn strcpy(d: ptr c_char, s: ptr const c_char) -> ptr c_char;
}
fn main() -> i32 { unsafe {
    var a: [10]c_char = [0, ..];
    strcpy(raw_ptr(a), "abcdef");
    var r: c_int = printf("%s\n", (&a[1]) as ptr const c_char);
    return 0;
} }