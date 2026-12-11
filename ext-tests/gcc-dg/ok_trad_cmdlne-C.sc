// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/cmdlne-C.c
// tags: portable needs-cpp c99
// c-note: dg-do preprocess with -C -traditional-cpp; test only checks that -C (keep comments) does not break #define parsing. SafeC has no preprocessor and no -C mode, so the directives and expansions are dropped by hand. main added (preprocess-only file).
fn main() -> i32 {
    return 0;
}
