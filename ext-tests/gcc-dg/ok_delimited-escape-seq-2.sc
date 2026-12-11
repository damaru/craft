// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/delimited-escape-seq-2.c
// tags: portable needs-libc c99
// c-note: dg-do compile -std=gnu99 -Wno-c++-compat -pedantic-errors; checks
// c-note: the dg-error "delimited escape sequences are only valid in" for
// c-note: the P2290R3 delimited escapes \u{1234}, \x{1234} and \o{1234} in a
// c-note: char32_t (U"") string under C99. SafeC has no char32_t typedef from
// c-note: __CHAR32_TYPE__ and no U"" literals, and its string lexer rejects
// c-note: all three delimited escapes (E100), so each escape is resolved by
// c-note: hand to its code point: char32_t becomes c_int and each U"..."
// c-note: literal becomes a two-element [2]c_int array [0x1234, 0] (value
// c-note: plus NUL) bound to a named var, with the pointers spelled
// c-note: raw_ptr(a) as in the C source. A main is added (compile-only C
// c-note: file, no main originally).
var a: [2]c_int = [0x1234, 0];
var b: [2]c_int = [0x1234, 0];
var c: [2]c_int = [0x1234, 0];
var pa: ptr c_int = raw_ptr(a);
var pb: ptr c_int = raw_ptr(b);
var pc: ptr c_int = raw_ptr(c);
fn main() -> i32 {
    return 0;
}
