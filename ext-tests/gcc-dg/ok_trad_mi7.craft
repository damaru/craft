// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/mi7.c
// tags: portable needs-cpp c99
// c-note: dg-do preprocess with -H -traditional-cpp; test only checks that headers starting with a stray ':' token are read twice (the guard does not cover the whole file). Hand-expanded: mi7a.h and mi7b.h each contain a lone ':' outside their #ifndef guards, which in this preprocess-only file is stray text with no surviving code; there are no declarations. main added (preprocess-only file).
fn main() -> i32 {
    return 0;
}
