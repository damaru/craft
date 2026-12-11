// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/gcc_diag-9.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile with -Wformat (bug 20740): like gcc_diag-8
// c-note: but "__gcc_host_wide_int__" is a typedef of int, a bad type,
// c-note: and gcc must diagnose (dg-error "'__gcc_host_wide_int__' is
// c-note: not defined as 'long' or 'long long'") instead of
// c-note: crashing. SafeC has no preprocessor, no GCC attributes
// c-note: and no __gcc_diag__ format checking, so the attribute is
// c-note: dropped, the typedef becomes a SafeC type alias keeping
// c-note: its name verbatim (C int is i32), and the variadic
// c-note: prototype becomes a bodiless extern "C" fn. The expected
// c-note: dg-error itself is a check-mode expectation with no SafeC
// c-note: diagnostic to carry it, so the translation is these
// c-note: declarations (no main: the C file is compile-only and has
// c-note: none).
extern "C" {
    fn bar(fmt: ptr const c_char, ...) -> c_int;
}
type __gcc_host_wide_int__ = i32;
