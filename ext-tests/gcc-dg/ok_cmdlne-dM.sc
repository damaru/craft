// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/cmdlne-dM.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -dM; the whole file is five macro definitions
// c-note: (objlike, funlike, funlike2 with ## pasting, varargs with #
// c-note: stringification of __VA_ARGS__, gnu_varargs with #y and ##)
// c-note: and no use of any of them; -dM only checks that the
// c-note: preprocess does not fail while dumping macro definitions.
// c-note: SafeC has no preprocessor, ## pasting, # stringification or
// c-note: __VA_ARGS__, and none of the macros is invoked, so nothing
// c-note: translatable remains beyond main (compile-only C file, no
// c-note: main originally).
fn main() -> i32 {
    return 0;
}
