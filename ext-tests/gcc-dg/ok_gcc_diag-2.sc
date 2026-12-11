// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/gcc_diag-2.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile with -Wformat (bug 20740): the test checks
// c-note: that using the __gcc_diag__ format attribute on bar when
// c-note: the magic typedef name "tree" is not defined at all (it is
// c-note: used as a parameter name of foo) is diagnosed rather than
// c-note: crashing gcc's format checker. SafeC has no preprocessor,
// c-note: no GCC attributes and no __gcc_diag__ format checking, so
// c-note: the attribute is dropped; the parameter-name use of tree
// c-note: becomes a bodiless extern "C" fn foo with an i32 parameter
// c-note: tree, and the variadic prototype becomes a bodiless extern
// c-note: "C" fn bar. The expected behaviour has no SafeC diagnostic
// c-note: to carry it, so the translation is these declarations
// c-note: (no main: the C file is compile-only and has none).
extern "C" {
    fn bar(fmt: ptr const c_char, ...) -> c_int;
    fn foo(tree: i32) -> c_int;
}
