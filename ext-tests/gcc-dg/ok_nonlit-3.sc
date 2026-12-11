// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/nonlit-3.c
// tags: portable needs-cpp c99 needs-libc
// c-note: dg-do compile -std=gnu99 -Wformat -Wformat-nonliteral; the
// c-note: non-literal warning has no SafeC counterpart. format.h's strftime
// c-note: resolved by hand (struct tm -> ptr void, size_t -> usize); tzset/
// c-note: localtime spellings unused here.
extern "C" {
    fn strftime(s: ptr c_char, max: usize, fmt: ptr const c_char, tp: ptr void) -> usize;
}

fn foo(s: ptr c_char, m: usize, tp: ptr void, fmt: ptr c_char) -> void {
    strftime(s, m, fmt, tp);
}
