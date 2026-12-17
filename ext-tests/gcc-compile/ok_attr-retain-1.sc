// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/attr-retain-1.c
// tags: portable c89 gcc-ext
// skip: __attribute__((used,retain)) and section(".data.used_foo_sec")
// skip: placement plus hot/cold are the observable point (dg-final
// skip: assembler section-flag scans); SafeC has no retain/section
// skip: placement equivalent.
