// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr118674.c
// tags: portable needs-cpp
// skip: a dg-do preprocess test whose whole content is the macro definition "#define M(__VA_ARGS__, ...)" with its two dg-error diagnostics (duplicate macro parameter '__VA_ARGS__' and '__VA_ARGS__' outside a C99 variadic macro); there is no translatable SafeC content.
