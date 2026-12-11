// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/comment.c
// tags: portable needs-cpp
// c-note: dg-do preprocess; the whole file is one unterminated comment
// c-note: "/* { dg-error ..." spanning to EOF, checked only for the
// c-note: "unterminated comment" error; SafeC comments are //-only and
// c-note: cannot span lines, so nothing is translatable beyond main.
fn main() -> i32 {
    return 0;
}
