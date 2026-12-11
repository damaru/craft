// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/sentinel-2.c
// tags: portable needs-libc c23
// c-note: dg-do compile (-std=c23 -Wformat); [[gnu::sentinel]] on
// c-note: foo/bar and nullptr_t/nullptr from <stddef.h>: SafeC has no
// c-note: attributes, no nullptr_t and no NULL macro, so the sentinel
// c-note: attribute and the warnings for the 0-sentinel calls are
// c-note: dropped, NULL/nullptr become a null-initialized
// c-note: ptr const c_char var (bare null aborts checker E399), and
// c-note: foo/bar become bodiless extern "C" variadic fns. foo's first
// c-note: int parameter is kept; the variadic-only bar spells its
// c-note: ellipsis as the sole parameter. baz becomes a SafeC fn
// c-note: (no main in C, none added); string literals for the
// c-note: variadic null arguments go through the null var.
extern "C" {
    fn foo(a: c_int, ...) -> void;
    fn bar(...) -> void;
}
fn baz(p: ptr const c_char) -> void {
    var vnull: ptr const c_char = null;
    foo(1, 2, vnull);
    foo(3, 4, 5, p);
    bar(vnull);
    bar(p);
    foo(6, 7, 0);
    bar(0);
    foo(8, 9, vnull);
    bar(vnull);
    return;
}
