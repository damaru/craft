// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/gcc_diag-4.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile with -Wformat (bug 20740): like gcc_diag-3
// c-note: but "tree" is a typedef of int, not a pointer type, and gcc
// c-note: must diagnose (dg-error "'tree' is not defined as a pointer
// c-note: type") instead of crashing. SafeC has no preprocessor, no
// c-note: GCC attributes and no __gcc_diag__ format checking, so
// c-note: the attribute is dropped, the typedef becomes a SafeC type
// c-note: alias keeping its name verbatim (C int is i32), and the
// c-note: variadic prototype becomes a bodiless extern "C" fn. The
// c-note: expected dg-error itself is a check-mode expectation with
// c-note: no SafeC diagnostic to carry it, so the translation is
// c-note: these declarations (no main: the C file is compile-only
// c-note: and has none).
extern "C" {
    fn bar(fmt: ptr const c_char, ...) -> c_int;
}
type tree = i32;
