// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/sec-1.c
// tags: portable needs-cpp c99 needs-libc
// c-note: dg-do compile (-std=gnu99 -Wformat -Wformat-security);
// c-note: #include "format.h" hand-resolved (no SafeC preprocessor):
// c-note: printf is declared extern "C" (ptr const c_char, ...) ->
// c-note: c_int. foo(s) keeps its printf(s) call; the dg-warning
// c-note: "no format arguments" is a GCC format-security diagnostic
// c-note: with no SafeC counterpart. main added (compile-only
// c-note: file).
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn foo(s: ptr c_char) -> void {
    printf(s);
    return;
}
fn main() -> i32 {
    return 0;
}
