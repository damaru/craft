// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr59743.c
// tags: portable c99 gcc-ext
// skip: __builtin_clz(0) in __udivmoddi4 initialises the loop
// skip: counter d; the builtin has no SafeC equivalent and its
// skip: argument 0 makes the C form undefined behaviour.
