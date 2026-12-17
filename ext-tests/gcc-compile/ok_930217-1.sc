// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/930217-1.c
// tags: portable c89 needs-cpp
// skip: the taken #else branch punns a float through a union whose
// skip: struct member is bit-fields s:1, e:8, f:23 and decrements
// skip: the e field; SafeC has no bit-fields, so the layout
// skip: dependence cannot be expressed.
