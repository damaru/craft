// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/mac-eol-at-eof.c
// tags: portable needs-cpp
// c-note: dg-do compile; tests no newline-at-eof warning when Mac
// c-note: (CR) line ending is used. SafeC has no preprocessor and no
// c-note: line-ending diagnostics, so the directive resolves by hand
// c-note: and only main remains (written with LF endings).
fn main() -> i32 {
    return 0;
}
