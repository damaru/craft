// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/widechar-1.c
// tags: portable c99 gcc-ext
// c-note: a wide literal has no SafeC spelling; L"a" "b" is the
// c-note: 3-element wide-code array [97, 98, 0] (and wchar_t is
// c-note: c_int). The char* type of s in C (with -fpermissive) is
// c-note: not preserved.
var s: [3]c_int = [97, 98, 0];
