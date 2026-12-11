// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr30786.c
// tags: portable needs-cpp needs-libc c99
// skip: a dg-do compile test whose content is "int x;" plus a bare "_Pragma" at end of file, checked only by dg-error diagnostics (parenthesized/expected) for the unterminated _Pragma; SafeC has no _Pragma operator, and hand-resolving it leaves only the unused x declaration, so no translatable content remains.
