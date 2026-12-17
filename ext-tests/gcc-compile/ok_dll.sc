// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/dll.c
// tags: portable c89 gcc-ext
// skip: dominated by __declspec(dllimport)/__declspec(dllexport) and the
// skip: __attribute__((dllimport)) function-pointer variable import
// skip: (dg-require-dll); SafeC has no dllimport/dllexport linkage
// skip: equivalent, and an extern fn-pointer variable cannot be declared.
