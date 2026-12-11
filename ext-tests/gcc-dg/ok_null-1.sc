// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/null-1.c
// tags: portable needs-cpp c99 needs-libc
// c-note: dg-do compile -std=gnu99 -Wformat; the null-format and
// c-note: too-many-arguments warnings have no SafeC counterpart. format.h
// c-note: resolved by hand: my_printf/my_format/dgettext are hand externs
// c-note: (the __attribute__ format/format_arg annotations are dropped).
// c-note: NULL is bound in a var np (a bare null argument is E399 and a
// c-note: const null is E601); "" is bound in a named const empty for
// c-note: raw_ptr(empty) as ptr const c_char.
extern "C" {
    fn my_printf(fmt: ptr const c_char, ...) -> void;
    fn my_format(fmt: ptr const c_char, arg: ptr const c_char) -> ptr const c_char;
    fn dgettext(domainname: ptr const c_char, msgid: ptr const c_char) -> ptr const c_char;
}

fn foo(i1: i32) -> void {
    var np: ptr const c_char = null;
    const empty: str = "";
    my_printf(np);
    my_printf(np, i1);
    my_printf(my_format(raw_ptr(empty) as ptr const c_char, np));
    my_printf(my_format(raw_ptr(empty) as ptr const c_char, np), i1);
    my_printf(dgettext(raw_ptr(empty) as ptr const c_char, np));
}
