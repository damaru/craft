// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/930927-1.c
// tags: portable c89
// c-note: wchar_t becomes c_int (a wide literal has no SafeC spelling);
// c-note: L"abcd" is the 5-element array [97, 98, 99, 100, 0].
var s: [5]c_int = [97, 98, 99, 100, 0];
