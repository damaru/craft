// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20031112-1.c
// tags: portable c89 needs-libc gcc-ext
// skip: the whole file is an extern __inline __finite definition
// skip: plus its redeclaration with an __asm__ label
// skip: (__typeof(__finite) __finite __asm__("" "__GI___finite"));
// skip: SafeC has no __asm__ label or __typeof__ redefinition
// skip: equivalent.
