// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/cmdlne-dU-10.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -nostdinc -P -dU; hand-expanded: "#define A B"
// c-note: and "#define B C", so the bare token A expands to C; -dU dumps
// c-note: are "#define B C" then "#define A B" (the file deliberately
// c-note: has no final newline, which SafeC does not model). SafeC has
// c-note: no preprocessor, so only main remains (compile-only C file,
// c-note: no main originally).
fn main() -> i32 {
    return 0;
}
