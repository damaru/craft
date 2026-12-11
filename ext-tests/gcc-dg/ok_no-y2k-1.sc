// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/no-y2k-1.c
// tags: portable needs-cpp c99 needs-libc
// c-note: dg-do compile -std=gnu99 -Wformat; the Y2K warning has no SafeC
// c-note: counterpart. format.h's strftime resolved by hand to cinclude
// c-note: time.h spellings (struct tm -> ptr void, size_t -> usize).
extern "C" {
    fn strftime(s: ptr c_char, max: usize, fmt: ptr const c_char, tp: ptr void) -> usize;
}

fn foo(s: ptr c_char, m: usize, tp: ptr void) -> void {
    strftime(s, m, "%y%c%x", tp);
}
