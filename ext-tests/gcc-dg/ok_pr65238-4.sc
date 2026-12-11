// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/pr65238-4.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -traditional-cpp; the same four malformed
// c-note: __has_attribute #if blocks as pr65238-2, with traditional-cpp
// c-note: diagnostics ("unterminated argument list invoking macro
// c-note: __has_attribute", "#if with no expression", "macro
// c-note: __has_attribute passed 2 arguments, but takes just 1",
// c-note: "missing ... in expression", "requires an identifier").
// c-note: None of the blocks has a C body, so nothing survives
// skip: all four #if __has_attribute blocks are dg-errors with no C body; no translatable SafeC content remains.
