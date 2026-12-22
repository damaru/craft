// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/defined-Wexpansion-to-defined.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -Wexpansion-to-defined; #define Z (empty) then
// c-note: bad0/bad1/bad2 expand "defined" in four contexts ("defined Z",
// c-note: "!bad1 Z", "!bad1 (Z)", "!bad2)"), each warning "may not be
// c-note: portable" and each #error silent because Z is defined; hand-
// c-note: resolved all four conditions are true, so no #error fires and
// c-note: nothing translatable remains beyond main (compile-only C file).
fn main() -> i32 {
    return 0;
}
