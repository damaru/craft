// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr61848.c
// tags: portable c89 gcc-ext needs-cpp
// skip: the definition places foo in a named .mysection section via
// skip: __attribute__((section)); SafeC has no named-section
// skip: equivalent and the dg scan looks for the assembler section.
