// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/warn-normalized-1.c
// tags: portable needs-cpp c99
// skip: a dg-do preprocess test (-std=gnu99 -Wnormalized=nfc) whose whole content is the bare UCN token \u0F43 checked only by the dg-warning "'\\U00000f43' is not in NFC" diagnostic; SafeC has no preprocessor or UCNs, its source must be ASCII (the lexer rejects every non-ASCII byte with E100), and there are no declarations or statements, so no translatable SafeC content remains.
