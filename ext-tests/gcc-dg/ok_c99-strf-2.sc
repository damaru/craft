// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/strfmon-2.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile -std=gnu99 -Wformat; the test checks the
// dg-warning for a missing fill character at the end of "%=". SafeC
// has no format checking and no preprocessor, so #include "format.h"
// is resolved by hand (only strfmon is used, declared variadic in
// extern "C"; format.h declares it as
// ssize_t strfmon(char*, size_t, const char*, ...) so the return is
// isize). The checker does not validate format strings, so the
// warned-about form type-checks as written. main is added (the C
// file is compile-only with no main).
extern "C" {
    fn strfmon(s: ptr c_char, m: usize, fmt: ptr const c_char, ...) -> isize;
}
fn foo(s: ptr c_char, m: usize) -> void {
    var r0: isize = strfmon(s, m, "%=");
    return;
}
fn main() -> i32 {
    return 0;
}
