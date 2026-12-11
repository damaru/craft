// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/asm_fprintf-5.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile with -Wformat (bug 20740): like
// c-note: asm_fprintf-2.c but typedef int __gcc_host_wide_int__;
// c-note: defines the magic name as the wrong type; gcc must
// c-note: diagnose (dg-error "'__gcc_host_wide_int__' is not
// c-note: defined as 'long' or 'long long'") instead of
// c-note: crashing. SafeC has no preprocessor, no GCC attributes
// c-note: and no asm_fprintf format checking, so the attribute
// c-note: is dropped, the typedef becomes a SafeC type alias
// c-note: keeping its name verbatim (C int is i32), and bar is a
// c-note: bodiless extern "C" fn. The expected dg-error itself
// c-note: is a check-mode expectation with no SafeC diagnostic
// c-note: to carry it, so the translation is these declarations.
extern "C" {
    fn bar(fmt: ptr const c_char, ...) -> c_int;
}
type __gcc_host_wide_int__ = i32;
