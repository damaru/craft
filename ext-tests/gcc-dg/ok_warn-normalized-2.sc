// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/warn-normalized-2.c
// tags: portable needs-cpp c99
// skip: a dg-do preprocess test (-std=gnu99 -Wnormalized=nfkc) whose whole content is the bare UCN token \u00AA checked only by the dg-warning "'\\U000000aa' is not in NFKC" diagnostic; SafeC has no preprocessor or UCNs, its source must be ASCII (the lexer rejects every non-ASCII byte with E100), and there are no declarations or statements, so no translatable SafeC content remains.
