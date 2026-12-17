// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/debugvlafunction-1.c
// tags: portable c89 gcc-ext
// skip: the local array is a VLA whose length is the difference of the
// skip: addresses of the extern trampoline labels dynreplace_trampoline and
// skip: dynreplace_trampoline_endlabel; SafeC array lengths must be constant
// skip: and there is no concrete size to concretise to.
