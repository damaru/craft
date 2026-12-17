// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr30311.c
// tags: portable c89 gcc-ext
// skip: dominated by inline asm in bar (asm("" : "=t" (d) : "0"
// skip: (x)) with a long double output); SafeC has no inline asm
// skip: and no long double to hold the x87-register result.
