// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/argcount.c
// tags: portable needs-cpp
// skip: a dg-do preprocess traditional-cpp test whose whole content is the macro definitions f(x)/g(x,y)/h() and calls (f(), f(1,), h(), g(), g(1,2,3), ...) checked only by dg-error/dg-bogus diagnostics about the number of macro arguments under traditional cpp; SafeC has no preprocessor, so nothing translatable remains.
