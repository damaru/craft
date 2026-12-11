// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/import1.c
// tags: portable needs-cpp
// skip: dg-do preprocess test (-Wno-deprecated) of the #import once-only optimization: it includes import1.h (guarded by IMPORT1_H, with a nested #ifdef BUG #error), then #imports it, then #undefs the guard, defines BUG and includes it again; the file must stay once-only so neither #error fires. SafeC has no preprocessor, #import, or include guards, so the whole test is preprocessor directives with no translatable content.
