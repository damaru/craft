// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/lexident.c
// tags: portable needs-cpp
// skip: dg-do preprocess test (-trigraphs -fdollars-in-identifiers) whose whole content, after the copyright comment, is two #define directives written with escaped newlines, a trigraph line-splice ("??/") and a '$' inside an identifier (foo_ and ba$r), each checked only by an #ifndef/#error pair. SafeC has no preprocessor, no trigraphs and no escaped-newline splicing in identifiers, so no translatable content remains.
