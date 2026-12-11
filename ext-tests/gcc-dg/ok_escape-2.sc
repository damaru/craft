// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/escape-2.c
// tags: portable needs-cpp c99
// c-note: dg-do compile -pedantic -std=c99; tests diagnostics for the
// c-note: non-ISO escapes '\e'/'\E' and the C99 wide '\u00a0' in #if
// c-note: lines and in foo. SafeC has no preprocessor and no escape
// c-note: diagnostics. Hand-resolved #if branches: '\e' (nonzero, true),
// c-note: L'\u00a0' (160, true) keep their branches; foo keeps the two
// c-note: assignments as their numeric values (27 for ESC, 160),
// c-note: since '\E'/'\e'/'\u' spellings are not available.
fn foo() -> void {
    var c: i32 = 27;
    c = 160;
    return;
}
fn main() -> i32 {
    return 0;
}
