// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/normalize-2.c
// tags: portable needs-cpp c99
// skip: a dg-do preprocess test (-std=c99 -Wnormalized=nfkc) whose whole content is the bare UCN tokens of normalize-1 (\u00AA now checked for "not in NFKC"), checked only by normalisation dg-warning diagnostics; SafeC has no preprocessor or UCNs and there are no declarations or statements, so no translatable content remains.
