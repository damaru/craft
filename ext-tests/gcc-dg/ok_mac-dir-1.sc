// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/mac-dir-1.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do run; tests that directives are allowed in macro
// c-note: arguments (Neil Booth, 26 Feb 2002). SafeC has no
// c-note: preprocessor, so both blocks are hand-expanded: f(1) is 1, so
// c-note: the first '#if f(1)' is true and 'if (f(0)) abort()' becomes
// c-note: 'if (0 != 0) { abort(); }'; the second block redefines f to
// c-note: '- 1', so '1 != f(2 - 1)' is '1 != 1', false, and abort() is
// c-note: not called. abort() is declared extern "C".
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    if (0 != 0) {
        abort();
    }
    if (1 != 1) {
        abort();
    }
    return 0;
}
