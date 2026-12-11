// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/skipping.c
// tags: portable needs-cpp
// skip: dg-do preprocess test whose whole content is #define F()/TRUE and #if 0 / #elif TRUE / #else / #endif plus a skipped bad #define, checked only by the absence of diagnostics (no expansion while skipping, TRUE expanded in #elif, no warn about __VA_ARGS__); SafeC has no preprocessor, every conditional resolves by hand to nothing, and there are no declarations or statements, so nothing translatable remains.
