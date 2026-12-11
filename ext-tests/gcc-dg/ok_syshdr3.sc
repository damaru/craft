// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/syshdr3.c
// tags: portable needs-cpp c99
// c-note: dg-do compile; test only checks warning suppression for macros from a system header. _Complex float and _Complex_I have no SafeC equivalent and are dropped. ONE_ULL (from syshdr3.h) is 1ULL; U_LL becomes c_ulonglong. The pedantic long-long warning has no SafeC counterpart.
var u: c_ulonglong = 1;
var v: c_ulonglong = 1;
fn main() -> i32 {
    return 0;
}
