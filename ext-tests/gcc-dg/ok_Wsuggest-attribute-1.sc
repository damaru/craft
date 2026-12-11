// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/Wsuggest-attribute-1.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile -Wsuggest-attribute=format (PR c/83966): the test checks
// that gcc/clang suggests the format attribute for vsnprintf. The declarations are
// translated by hand: #include "format.h" is resolved (vsnprintf is declared there
// as extern int vsnprintf (char *, size_t, const char *, va_list), with the
// format attribute on its _gnu spelling); va_list has no corpus spelling in
// ext-tests/c-tests, so it is an opaque ptr void; const char *f is ptr const
// c_char, zero-initialised to null as an uninitialised C declaration; and
// __typeof (vsnprintf ("foo", 0U, f, va)) T resolves to T declared as the
// int return type of vsnprintf, i.e. i32.
var va: ptr void = null;
var f: ptr const c_char = null;
var T: i32 = 0;
