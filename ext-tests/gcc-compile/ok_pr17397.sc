// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr17397.c
// tags: portable c99 needs-libc
// skip: the local VLA char s[cols + 2] has a run-time size from extern
// skip: cols and no concrete size is used anywhere; SafeC array lengths
// skip: must be compile-time constants and SafeC has no VLAs.
