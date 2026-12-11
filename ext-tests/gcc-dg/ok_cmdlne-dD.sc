// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/cmdlne-dD.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -dD; the whole file is five macro definitions
// c-note: (objlike, funlike, funlike2 with ## pasting, varargs with #
// c-note: stringification and __VA_ARGS__, gnu_varargs with ##) and no
// c-note: use of any of them; -dD only checks that macro definitions are
// c-note: preserved in the dump and the preprocess does not fail. SafeC
// c-note: has no preprocessor, ## pasting, # stringification or
// c-note: __VA_ARGS__, and none of the macros is invoked, so nothing
// c-note: translatable remains beyond main (compile-only C file, no
// c-note: main originally).
fn main() -> i32 {
    return 0;
}
