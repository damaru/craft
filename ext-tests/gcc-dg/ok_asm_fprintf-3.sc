// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/asm_fprintf-3.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile with -Wformat (bug 20740): like
// c-note: asm_fprintf-2.c but the magic name is also used as an
// c-note: identifier, a parameter name (int __gcc_host_wide_int__),
// c-note: before the __asm_fprintf__ attribute on bar is checked;
// c-note: gcc must still diagnose (dg-error "'__gcc_host_wide_int__'
// c-note: is not defined as a type") instead of crashing. SafeC
// c-note: has no preprocessor, no GCC attributes and no
// c-note: asm_fprintf format checking, so the attribute is dropped
// c-note: and the two prototypes become bodiless extern "C" fns,
// c-note: foo keeping its parameter name verbatim. The expected
// c-note: dg-error itself is a check-mode expectation with no
// c-note: SafeC diagnostic to carry it, so the translation is the
// c-note: accepted prototypes alone.
extern "C" {
    fn foo(a: i32) -> void;
    fn bar(fmt: ptr const c_char, ...) -> c_int;
}
