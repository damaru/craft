// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/if-mop.c
// tags: portable needs-cpp
// skip: dg-do preprocess test whose whole content is eight ill-formed #if lines (empty expression, bare ~, "3 + * 6 + 4", "2 ~2", "1 + 2 (3)", "(2) 4 * 2", "== 2", "(==2)"), each annotated dg-error for the missing operand/operator diagnostic; SafeC has no preprocessor and its checker rejects those forms for unrelated reasons, so the diagnostics are the whole test and no translatable content remains.
