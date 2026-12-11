// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/if-paren.c
// tags: portable needs-cpp
// skip: dg-do preprocess test of parentheses in #if lines; the two well-formed lines (16 * (1) + 4 != 20, 16 * 1 + 4 != 20) carry silent dg-bogus #error guards, and the rest are dg-error diagnostics (empty () and the three "simple parens" lines whose #error is expected to fire) with no SafeC counterpart. SafeC has no preprocessor, and its checker rejects the error forms for unrelated reasons, so no translatable content remains.
