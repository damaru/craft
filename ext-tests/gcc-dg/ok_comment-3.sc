// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/comment-3.c
// tags: portable needs-cpp
// c-note: dg-do preprocess (traditional-cpp implied by path); the whole
// c-note: test is "#if 0" / "#endif //" checking only the "extra tokens"
// c-note: warning for a // comment traditional cpp does not accept;
// c-note: hand-resolved the #if 0 block is empty and SafeC has no
// c-note: preprocessor, so nothing translatable remains beyond main.
fn main() -> i32 {
    return 0;
}
