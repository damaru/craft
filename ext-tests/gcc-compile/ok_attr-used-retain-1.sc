// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/attr-used-retain-1.c
// tags: portable c89 gcc-ext
// skip: __attribute__((used))/section(".data.used_foo_sec") placement
// skip: plus hot/cold are the observable point (dg-final assembler
// skip: absence scans for the R section flag); SafeC has no
// skip: retain/section placement equivalent.
