// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20020210-1.c
// tags: portable c99
// skip: the parameter is a struct with a variable-length member
// skip: int b[a] (a runtime-sized VLA member whose length depends on
// skip: the other parameter a); SafeC array lengths must be constant,
// skip: so there is no equivalent spelling.
