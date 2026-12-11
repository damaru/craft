// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/escape.c
// tags: portable needs-cpp c89
// c-note: dg-do compile -Wtraditional -std=c89; tests traditional-mode
// c-note: diagnostics for '\a', hex escapes and wide '\u00a1' in #if
// c-note: lines and in foo. SafeC has no preprocessor and no escape
// c-note: diagnostics. Hand-resolved #if branches: '\a' (7, true),
// c-note: '\x1a' != 26 (false, so the #error branch is dead),
// c-note: L'\u00a1' (161, true) keep their branches; foo keeps the
// c-note: three assignments as their numeric values (7, 161, 161),
// c-note: since the '\a'/'\x..'/'\u' spellings are not available.
fn foo() -> void {
    var c: i32 = 7;
    c = 161;
    c = 161;
    return;
}
fn main() -> i32 {
    return 0;
}
