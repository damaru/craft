// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/cxxcom2.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -pedantic -std=c89 -Wall; #include "cxxcom2.h"
// c-note: resolved by hand: the header is "#pragma GCC system_header" plus
// c-note: one // comment (dg-bogus, no warning in a system header), checked
// c-note: by scan-file-not for "is not in C89"; SafeC has no preprocessor,
// c-note: #pragma or system headers, so nothing translatable remains
// c-note: beyond main.
fn main() -> i32 {
    return 0;
}
