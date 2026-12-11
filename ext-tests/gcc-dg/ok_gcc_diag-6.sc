// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/gcc_diag-6.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile with -Wformat (bug 20740): like gcc_diag-5
// c-note: but "location_t" is defined as a variable (int
// c-note: location_t), and gcc must diagnose (dg-error "'location_t'
// c-note: is not defined as a type") instead of crashing. SafeC has
// c-note: no preprocessor, no GCC attributes and no __gcc_diag__
// c-note: format checking, so the attribute is dropped, int
// c-note: location_t becomes an item-level var, and the variadic
// c-note: prototype becomes a bodiless extern "C" fn. The expected
// c-note: dg-error itself is a check-mode expectation with no SafeC
// c-note: diagnostic to carry it, so the translation is these
// c-note: declarations (no main: the C file is compile-only and
// c-note: has none).
extern "C" {
    fn bar(fmt: ptr const c_char, ...) -> c_int;
}
var location_t: i32 = 0;
