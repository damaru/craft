// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/escape-1.c
// tags: portable needs-cpp
// c-note: dg-do compile; tests diagnostics for bad escape sequences in
// c-note: #if lines and in foo. SafeC has no preprocessor and no escape
// c-note: diagnostics, and the invalid escapes ('\x' with no digits,
// c-note: '\x400'/'\400' out of range, '\p' unknown) cannot be spelled.
// c-note: Hand-resolved #if branches: '\x0ff' (255, true), '\377' (255,
// c-note: true), '\177' == 0x7f (true, so the #error branch is dead),
// c-note: '\0377' (255, true) keep their valid values; foo keeps the
// c-note: valid assignments c = '\x0ff' and c = '\377' (as i32 hex/octal
// c-note: values 255), and the invalid ones are dropped by hand.
fn foo() -> void {
    var c: i32 = 0;
    c = 255;
    c = 255;
    return;
}
fn main() -> i32 {
    return 0;
}
