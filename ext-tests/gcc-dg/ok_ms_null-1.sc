// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_null-1.c
// tags: portable needs-cpp c99 needs-libc
// c-note: dg-do compile -std=gnu99 -Wformat; format/format_arg
// c-note: attributes and null-format warnings have no SafeC
// c-note: counterpart, so the calls are kept with plain extern "C"
// c-note: fns. NULL is bound in a var ptr (bare null aborts the
// c-note: checker); "" is bound in a named const. dgettext has no
// c-note: cinclude header here, hand-declared extern "C".
extern "C" {
    fn my_printf(fmt: ptr const c_char, ...) -> void;
    fn my_format(a: ptr const c_char, b: ptr const c_char) -> ptr const c_char;
    fn dgettext(domain: ptr const c_char, msg: ptr const c_char) -> ptr const c_char;
}

const EMPTY: str = "";

fn foo(i1: i32) -> void {
    var np: ptr const c_char = null;
    my_printf(np);
    my_printf(np, i1);
    my_printf(my_format(raw_ptr(EMPTY) as ptr const c_char, np));
    my_printf(my_format(raw_ptr(EMPTY) as ptr const c_char, np), i1);
    my_printf(dgettext(raw_ptr(EMPTY) as ptr const c_char, np));
}
