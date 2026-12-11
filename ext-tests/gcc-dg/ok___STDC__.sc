// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/__STDC__.c
// tags: portable needs-cpp
// skip: a dg-do preprocess traditional-cpp test whose whole content is `#if defined __STDC__` / `#error __STDC__ defined` with a dg-bogus check that __STDC__ is not defined under traditional cpp; SafeC has no preprocessor, so nothing translatable remains.
