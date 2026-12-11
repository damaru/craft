// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/gcc_diag-7.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile with -Wformat (bug 20740): like gcc_diag-2
// c-note: but the magic typedef name is "__gcc_host_wide_int__", not
// c-note: defined at all (used as a parameter name of foo); gcc must
// c-note: diagnose rather than crashing. SafeC has no preprocessor,
// c-note: no GCC attributes and no __gcc_diag__ format checking, so
// c-note: the attribute is dropped; the parameter-name use becomes
// c-note: a bodiless extern "C" fn foo with an i32 parameter
// c-note: __gcc_host_wide_int__, and the variadic prototype becomes
// c-note: a bodiless extern "C" fn bar. The expected behaviour has
// c-note: no SafeC diagnostic to carry it, so the translation is
// c-note: these declarations (no main: the C file is compile-only
// c-note: and has none).
extern "C" {
    fn bar(fmt: ptr const c_char, ...) -> c_int;
    fn foo(__gcc_host_wide_int__: i32) -> c_int;
}
