// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/asm_fprintf-4.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile with -Wformat (bug 20740): like
// c-note: asm_fprintf-2.c but int __gcc_host_wide_int__; defines
// c-note: the magic name as a variable, not a type, before the
// c-note: __asm_fprintf__ attribute on bar; gcc must still
// c-note: diagnose (dg-error "'__gcc_host_wide_int__' is not
// c-note: defined as a type") instead of crashing. SafeC has no
// c-note: preprocessor, no GCC attributes and no asm_fprintf
// c-note: format checking, so the attribute is dropped, the
// c-note: variable becomes a zero-initialized item-level var
// c-note: keeping its name verbatim, and bar is a bodiless
// c-note: extern "C" fn. The expected dg-error itself is a
// c-note: check-mode expectation with no SafeC diagnostic to
// c-note: carry it, so the translation is these declarations.
extern "C" {
    fn bar(fmt: ptr const c_char, ...) -> c_int;
}
var __gcc_host_wide_int__: i32 = 0;
