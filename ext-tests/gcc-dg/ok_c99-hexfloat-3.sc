// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/c99-hexfloat-3.c
// tags: portable needs-cpp c99
// c-note: dg-do compile -std=iso9899:1999 -pedantic-errors; the whole
// c-note: test is the file-scope definition "double d = 0x.2p2;" with a
// c-note: dg-bogus expecting no "radix 16" error (hex floating constants
// c-note: are C99). The hex float 0x.2p2 = 0.5 is written as the equal
// c-note: decimal 0.5 (SafeC spells no hex floats in this form here). d
// c-note: decimal 0.5 (SafeC spells no hex floats in this form here).
// c-note: d is a file-scope var, not a const: a float in compile-time
// c-note: code is E603. main is added (compile-only C file, no main).
var d: f64 = 0.5;
fn main() -> i32 {
    return 0;
}
