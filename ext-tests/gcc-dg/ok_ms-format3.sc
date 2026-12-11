// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms-format3.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile -std=iso9899:1999 -pedantic -Wformat
// c-note: -Wno-pedantic-ms-format (target mingw only); tests the MS
// c-note: %I length modifier on the Windows pointer-sized types
// c-note: (LONG_PTR, ULONG_PTR, DWORD_PTR, UINT_PTR, SIZE_T).
// c-note: <windows.h> is hand-resolved: on this 64-bit target all
// c-note: five are pointer-sized, LONG_PTR signed (isize) and the
// c-note: others unsigned (usize). SafeC has no format checking, so
// c-note: the %I forms type-check as written; #include "format.h"
// c-note: is hand-resolved (only printf is used).
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn foo(l: isize, u: usize, d: usize, p: usize, s: usize) -> void {
    var r1: c_int = printf("%Id\n", l);
    var r2: c_int = printf("%Iu\n", u);
    var r3: c_int = printf("%Iu\n", d);
    var r4: c_int = printf("%Iu\n", p);
    var r5: c_int = printf("%Iu\n", s);
    return;
}
fn main() -> i32 {
    return 0;
}
