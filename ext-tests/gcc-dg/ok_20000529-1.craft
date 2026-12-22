// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/20000529-1.c
// tags: portable needs-cpp
// c-note: dg-do compile; glibc-exposed regression for macro expansion on #if lines.
// c-note: SHLIB_COMPAT(lib, introduced, obsoleted) expands to
// c-note: (!(ABI_##lib##_##obsoleted - 0) || ((ABI_##lib##_##introduced - 0) < (ABI_##lib##_##obsoleted - 0))).
// c-note: token-pasting gives ABI_libc_GLIBC_2_1 and ABI_libc_GLIBC_2_0, both undefined,
// c-note: so in #if they are 0: (!(0 - 0) || ((0 - 0) < (0 - 0))) = (1 || 0) = true.
// c-note: #if 0 / #elif <true> takes the elif branch; surviving content is "int" + "x;",
// c-note: an uninitialized C int, which follows as var x: i32 = 0.
var x: i32 = 0;