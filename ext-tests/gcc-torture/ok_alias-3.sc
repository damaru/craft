// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/alias-3.c
// tags: portable c89 needs-libc gcc-ext
// skip: test depends on __attribute__((alias("a"))) making b an alias of
// skip: a (increment through b must change a); SafeC has no alias
// skip: attribute equivalent.
