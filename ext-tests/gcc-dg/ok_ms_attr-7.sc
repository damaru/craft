// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_attr-7.c
// tags: portable needs-cpp c99 needs-libc
// c-note: dg-do compile -std=gnu99 -Wformat; tests applying the
// c-note: ms_printf format/format_arg attributes to function-pointer
// c-note: types in prefix, postfix and nested declarator positions.
// c-note: #define DONT_GNU_PROTOTYPE and #include "format.h" are
// c-note: hand-resolved (no SafeC preprocessor); the
// c-note: __attribute__((...)) have no SafeC equivalent and are
// c-note: dropped. SafeC function types cannot spell a variadic (...)
// c-note: parameter and a bare null fn-typed place fails E311 (as in
// c-note: ok_attr-7.sc), so the four function-pointer variables and
// c-note: tformat_arg become item-level ptr void null vars, and baz
// c-note: is kept as plain foreign variadic declarations plus calls
// c-note: through the ptr void slots via `as` casts to the extern
// c-note: signatures. Every "%" call carries a dg-warning "format"
// c-note: in C and drops with the attribute. Dereferencing call
// c-note: syntax (*p)(...) becomes the cast call form.
extern "C" {
    fn tformatprintf0(fmt: ptr const c_char, ...) -> void;
    fn tformatprintf1(fmt: ptr const c_char, ...) -> void;
    fn tformatprintf2(fmt: ptr const c_char, ...) -> void;
    fn tformatprintf3(fmt: ptr const c_char, ...) -> void;
    fn tformat_arg(s: ptr const c_char) -> ptr c_char;
}
var pf0: ptr void = null;
var pf1: ptr void = null;
var pf2: ptr void = null;
var pf3: ptr void = null;
var parg: ptr void = null;
fn baz(i: i32) -> void {
    tformatprintf0("%d", i);
    var a1: ptr c_char = tformat_arg("%d");
    tformatprintf0(a1 as ptr const c_char, i);
    tformatprintf0("%");
    var a2: ptr c_char = tformat_arg("%");
    tformatprintf0(a2 as ptr const c_char, i);
    tformatprintf1("%d", i);
    var a3: ptr c_char = tformat_arg("%d");
    tformatprintf1(a3 as ptr const c_char, i);
    tformatprintf1("%");
    var a4: ptr c_char = tformat_arg("%");
    tformatprintf1(a4 as ptr const c_char, i);
    tformatprintf2("%d", i);
    var a5: ptr c_char = tformat_arg("%d");
    tformatprintf2(a5 as ptr const c_char, i);
    tformatprintf2("%");
    var a6: ptr c_char = tformat_arg("%");
    tformatprintf2(a6 as ptr const c_char, i);
    tformatprintf3("%d", i);
    var a7: ptr c_char = tformat_arg("%d");
    tformatprintf3(a7 as ptr const c_char, i);
    tformatprintf3("%");
    var a8: ptr c_char = tformat_arg("%");
    tformatprintf3(a8 as ptr const c_char, i);
    return;
}
fn main() -> i32 {
    return 0;
}
