// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/cmdlne-dU-22.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -nostdinc -P -dU; AAA, BBB, CCC are all
// c-note: undefined, so each #ifndef branch is taken and the preprocessed
// c-note: output is "AAA is undefined" / "BBB is undefined" / "CCC is
// c-note: undefined", plus -dU dump lines "#undef AAA" / "#undef BBB" /
// c-note: "#undef CCC"; SafeC has no preprocessor, so nothing remains
// c-note: but main (compile-only C file).
fn main() -> i32 {
    return 0;
}
