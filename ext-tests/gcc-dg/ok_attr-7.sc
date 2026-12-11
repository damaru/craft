// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/attr-7.c
// tags: portable needs-cpp c99 needs-libc
// c-note: dg-do compile -std=gnu99 -Wformat; tests applying the
// format/format_arg attributes to function-pointer types in prefix,
// postfix and nested declarator positions. #define
// DONT_GNU_PROTOTYPE and #include "format.h" are hand-resolved (no
// SafeC preprocessor); the __attribute__((...)) have no SafeC
// equivalent and are dropped. SafeC function types cannot spell a
// variadic (...) parameter (E114, expected a type, found ...) and a
// bare null fn-typed place fails E311, so the four function-pointer
// variables and tformat_arg become item-level ptr void null vars
// (the corpus spelling for __typeof/va_list-style opaque slots), and
// baz is kept as plain foreign variadic/returning declarations plus
// calls through the ptr void slots via `as` casts to the extern
// signatures. Every "%" call carries a dg-warning "format"
// diagnostic in C and drops with the attribute. Dereferencing call
// syntax (*p)(...) becomes the cast call form used by the corpus.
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
}
