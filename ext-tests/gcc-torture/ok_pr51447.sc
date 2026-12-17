// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr51447.c
// tags: portable c89 needs-libc gcc-ext
// skip: test is dominated by computed goto with label values
// skip: (&&nonlocal_lab passed to a nested function which gotos it)
// skip: and a register variable; SafeC has no label-value or
// skip: nested-function equivalent.
