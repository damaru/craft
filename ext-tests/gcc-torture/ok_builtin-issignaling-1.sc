// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/builtin-issignaling-1.c
// tags: portable c99 needs-libc gcc-ext
// skip: test is dominated by __builtin_issignaling and the
// skip: __builtin_nans/__builtin_nan family (signaling NaNs), with
// skip: asm volatile barriers; SafeC has no equivalent builtins or
// skip: signaling-NaN construction.
