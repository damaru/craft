// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/comment-2.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -traditional-cpp -Wcomments; the whole file is
// c-note: /* /* */ nested-comment lines (a "within comment" warning, then
// c-note: an unterminated /* */ spanning to EOF in traditional mode, line
// c-note: 2 of the second block) checked only by those warnings; SafeC has
// c-note: no preprocessor and //-comments cannot nest or span lines, so
// c-note: nothing translatable remains beyond main.
fn main() -> i32 {
    return 0;
}
