// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr60014-2.c
// tags: portable needs-cpp c99
// c-note: dg-do compile; hand-expanded #include "pr60014-2.h": X is
// c-note: _Pragma("GCC diagnostic push"); with its trailing semicolon,
// c-note: so the invocation line contributes only ";" from the header.
// c-note: The pragma itself has no SafeC form and is dropped. char
// c-note: *should_warn = 1 (original warns -Wint-conversion; the
// c-note: int-to-pointer conversion is kept as a null pointer: E314
// c-note: rejects the integer-to-pointer cast pr60014-1 uses, which
// c-note: no longer type-checks), placed in main as in ok_pr60014-1.sc.
fn main() -> i32 {
    var should_warn: ptr c_char = null;
    return 0;
}
