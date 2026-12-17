// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr97764.c
// tags: portable c89 needs-libc gcc-ext
// skip: depends on C bit-field layout: a 28-bit signed field c assigned -1 adjacent to a 1-bit field d, checking the value does not spill into d; SafeC structs have no bit-fields or layout control.
