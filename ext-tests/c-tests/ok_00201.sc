// source: refs/c-testsuite/tests/single-exec/00201.c
// tags: portable c89 needs-libc needs-cpp
// review: ok
// run: 42
// c-note: the CAT/AB macro pastes CAT(A,B)(x) into xy, so the program
// just prints the variable xy
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn main() -> i32 { unsafe {
    var xy: i32 = 42;
    var r: c_int = printf("%d\n", xy);
    return 0;
} }