// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/cmdlne-dU-23.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -P -dU; verifies __FILE__ never appears in the
// c-note: -dU dump when tested with #ifdef (its branch drops); SafeC has
// c-note: no preprocessor and no __FILE__, so nothing is translatable
// c-note: beyond main (compile-only C file).
fn main() -> i32 {
    return 0;
}
