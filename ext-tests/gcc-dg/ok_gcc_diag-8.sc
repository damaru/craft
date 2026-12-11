// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/gcc_diag-8.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile with -Wformat (bug 20740): like gcc_diag-7
// c-note: but "__gcc_host_wide_int__" is defined as a variable (int
// c-note: __gcc_host_wide_int__), and gcc must diagnose (dg-error
// c-note: "'__gcc_host_wide_int__' is not defined as a type") instead
// c-note: of crashing. SafeC has no preprocessor, no GCC attributes
// c-note: and no __gcc_diag__ format checking, so the attribute is
// c-note: dropped, the int becomes an item-level var, and the
// c-note: variadic prototype becomes a bodiless extern "C" fn. The
// c-note: expected dg-error itself is a check-mode expectation with
// c-note: no SafeC diagnostic to carry it, so the translation is
// c-note: these declarations (no main: the C file is compile-only
// c-note: and has none).
extern "C" {
    fn bar(fmt: ptr const c_char, ...) -> c_int;
}
var __gcc_host_wide_int__: i32 = 0;
