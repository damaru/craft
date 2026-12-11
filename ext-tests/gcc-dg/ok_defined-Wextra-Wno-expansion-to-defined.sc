// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/defined-Wextra-Wno-expansion-to-defined.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -Wextra -Wno-expansion-to-defined; the test
// c-note: checks that -Wno-expansion-to-defined suppresses the "may not be
// c-note: portable" warnings for macros expanding into a defined operator.
// c-note: Hand-expanded (SafeC has no preprocessor): #define Z makes Z
// c-note: defined, so bad0 (defined Z), bad1 (defined, completed by the
// c-note: following Z or (Z) in each #if) and bad2 (defined (Z, completed
// c-note: by the closing paren in its #if) are all true, !badN is false,
// c-note: and no #error fires. Only main remains (compile-only C file).
fn main() -> i32 {
    return 0;
}
