// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/include5.c
// tags: portable needs-cpp
// skip: preprocess-only test whose whole content is four #include lines with macros expanding to empty after the include name (EMPTY_OBJ object-like and EMPTY_FUNC() function-like, for both <stddef.h> and "stddef.h"), checking that trailing empty expansions are accepted. SafeC has no preprocessor, no macro expansion and no #include directive, so no translatable content remains.
