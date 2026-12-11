// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr65238-2.c
// tags: portable needs-cpp
// c-note: dg-do preprocess; all four #if blocks are malformed
// c-note: __has_attribute uses and are dg-errors ("requires an
// c-note: identifier", "missing ... after __has_attribute", "missing
// c-note: binary operator before token unused", "missing ... in
// c-note: expression"): the argument is missing, an unterminated
// c-note: call, a two-argument call, and a nested __has_attribute
// c-note: respectively. None of the blocks has a C body, so nothing
// c-note: survives preprocessing. skip: every #if block is a
// c-note: dg-error with no translatable content; SafeC has no
// c-note: preprocessor __has_attribute to reproduce the diagnostics.
// skip: all four #if __has_attribute blocks are dg-errors with no C body; no translatable SafeC content remains.
