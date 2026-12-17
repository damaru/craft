// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr70190.c
// tags: portable c89 gcc-ext
// skip: the test is built on computed goto through a table of
// skip: label values (&&l1, &&l2) and goto *(b[1]); SafeC has no
// skip: label-value or computed-goto equivalent.
