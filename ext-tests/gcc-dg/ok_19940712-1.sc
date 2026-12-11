// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/19940712-1.c
// tags: portable needs-cpp
// c-note: a "dg-do preprocess" test (PR 4713) about unterminated comments that
// span files: 19940712-1.h, 19940712-1a.h and 19940712-1b.h each end with an
// unclosed "/*" and exist only to trigger the "unterminated comment" diagnostics
// (SafeC comments cannot span lines, so the headers inline to nothing). The
// translatable part is main, which returns 0.

fn main() -> i32 {
    return 0;
}
