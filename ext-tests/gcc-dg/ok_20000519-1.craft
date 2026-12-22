// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/20000519-1.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -ansi; a preprocessor crash regression around
// token-pasting. Hand-resolving the macro chain: foo is empty,
// __CAT__(a,b,c,d) is a##b##c##d, CAT(a,b,c,d) forwards to __CAT__, and
// bar is defined as CAT(,foo,bar,). So the lone token bar expands to
// foobar — a single identifier with no declaration and no statement;
// nothing else in the file survives expansion.
// skip: only the undeclared identifier foobar remains after hand-expansion; nothing translatable.