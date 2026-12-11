// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/cmdlne-dU-15.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -nostdinc -P -dU; in "#if A" the undefined
// c-note: identifier A is 0, so the branch drops (empty anyway), the
// c-note: preprocessed output is empty and there is no -dU dump line at
// c-note: all (#if tests do not dump "#undef", unlike #ifdef). SafeC has
// c-note: no preprocessor, so only main remains (compile-only C file,
// c-note: no main originally).
fn main() -> i32 {
    return 0;
}
