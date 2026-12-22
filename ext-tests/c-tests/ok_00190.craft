// source: refs/c-testsuite/tests/single-exec/00190.c
// tags: portable c89 needs-libc needs-cpp
// review: ok
// run: yo
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn fred() -> void { unsafe {
    var r: c_int = printf("yo\n");
} }
fn main() -> i32 {
    fred();
    return 0;
}
