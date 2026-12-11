// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr60014-3.c
// tags: portable needs-cpp c99
// c-note: dg-do compile; hand-expanded #include "pr60014-3.h": P(x) is
// c-note: _Pragma(#x), so P(GCC diagnostic) is a _Pragma with no SafeC
// c-note: form and is dropped; the line continuation after it splices
// c-note: the two lines. const char *should_warn = 1 (original warns
// c-note: -Wint-conversion; the int-to-pointer conversion is kept as
// c-note: a null pointer: E314 rejects the integer-to-pointer cast
// c-note: pr60014-1 uses, which no longer type-checks), placed in
// c-note: main as in ok_pr60014-1.sc.
fn main() -> i32 {
    var should_warn: ptr const c_char = null;
    return 0;
}
