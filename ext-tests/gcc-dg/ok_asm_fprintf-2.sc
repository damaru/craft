// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/asm_fprintf-2.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile with -Wformat (bug 20740): the test checks
// c-note: (dg-error "'__gcc_host_wide_int__' is not defined as a
// c-note: type") that using the __asm_fprintf__ format attribute on
// c-note: bar when the magic typedef name __gcc_host_wide_int__ is
// c-note: not used at all is diagnosed rather than crashing gcc's
// c-note: format checker. SafeC has no preprocessor, no GCC
// c-note: attributes and no asm_fprintf format checking, so
// c-note: __attribute__((__format__(__asm_fprintf__, 1, 2))) has
// c-note: no counterpart and is dropped; the lone variadic
// c-note: prototype becomes a bodiless extern "C" fn, matching the
// c-note: hand-written foreign spellings in ok_19990407-1.sc. The
// c-note: expected dg-error itself is a check-mode expectation
// c-note: with no SafeC diagnostic to carry it, so the translation
// c-note: is the accepted prototype alone.
extern "C" {
    fn bar(fmt: ptr const c_char, ...) -> c_int;
}
