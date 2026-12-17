// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr92904.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// skip: dominated by va_arg traversal with stdarg.h passing
// skip: __int128 and aligned struct values (S/T/U/V/W/X) through
// skip: variadic calls with 0..9 dummy arguments; SafeC has no
// skip: variadic functions or va_arg, no 128-bit integer type, and
// skip: the argument variability/ABI placement is the point.
