// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/gcc_gfc-2.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile -Wformat; PR c/35436: locus is an array of
// c-note: void and foo carries the __gcc_gfc__ format attribute.
// c-note: SafeC has no GCC attributes and no format checking, so
// c-note: the typedef (an array of void, invalid in SafeC) and the
// c-note: attribute are dropped, foo becomes a bodiless variadic
// c-note: extern "C" fn, and the warned-about call is kept as
// c-note: written. main is added (compile-only C file, no main).
extern "C" {
    fn foo(fmt: ptr const c_char, ...) -> void;
}
fn bar() -> void {
    foo("%L", 0);
    return;
}
fn main() -> i32 {
    return 0;
}
