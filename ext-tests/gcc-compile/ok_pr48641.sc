// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr48641.c
// tags: portable c99 gcc-ext needs-cpp
// skip: dominated by __builtin_modf/__builtin_copysign and the
// skip: f/l variants (macros CSF/CSD/CSL/MODFF/MODFD/MODFL): the
// skip: test is about GCC builtin folding of modf/copysign under
// skip: -fno-tree-ccp/-fno-tree-copy-prop; SafeC has no equivalent
// skip: builtins and long double maps to f64 at best.
