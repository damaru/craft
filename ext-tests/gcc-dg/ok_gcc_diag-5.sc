// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/gcc_diag-5.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile with -Wformat (bug 20740): like gcc_diag-2
// c-note: but the magic typedef name is "location_t", not defined at
// c-note: all (used as a parameter name of foo); gcc must diagnose
// c-note: rather than crashing. SafeC has no preprocessor, no GCC
// c-note: attributes and no __gcc_diag__ format checking, so the
// c-note: attribute is dropped; the parameter-name use of
// c-note: location_t becomes a bodiless extern "C" fn foo with an
// c-note: i32 parameter location_t, and the variadic prototype
// c-note: becomes a bodiless extern "C" fn bar. The expected
// c-note: behaviour has no SafeC diagnostic to carry it, so the
// c-note: translation is these declarations (no main: the C file
// c-note: is compile-only and has none).
extern "C" {
    fn bar(fmt: ptr const c_char, ...) -> c_int;
    fn foo(location_t: i32) -> c_int;
}
