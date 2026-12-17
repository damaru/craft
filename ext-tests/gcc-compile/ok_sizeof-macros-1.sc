// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/sizeof-macros-1.c
// tags: portable c89 needs-cpp gcc-ext
// c-note: the GCC __SIZEOF_* builtin macros and __SIZE_TYPE__ /
// c-note: __WCHAR_TYPE__ / __WINT_TYPE__ / __PTRDIFF_TYPE__ names
// c-note: have no SafeC spelling; each ternary size resolves to 1
// c-note: by hand on this target (int 4, long 8, long long 8,
// c-note: short 2, pointer 8, float 4, double 8, long double 16,
// c-note: size_t 8, wchar_t 4, wint_t 4, ptrdiff_t 8 bytes), so
// c-note: every array is [1]i32, as in C.
var a: [1]i32 = [0];
var b: [1]i32 = [0];
var c: [1]i32 = [0];
var d: [1]i32 = [0];
var e: [1]i32 = [0];
var f: [1]i32 = [0];
var g: [1]i32 = [0];
var h: [1]i32 = [0];
var i: [1]i32 = [0];
var j: [1]i32 = [0];
var k: [1]i32 = [0];
var l: [1]i32 = [0];