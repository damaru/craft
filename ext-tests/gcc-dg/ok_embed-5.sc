// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/embed-5.c
// tags: portable needs-cpp c23
// skip: a dg-do run test (-std=c23 -pedantic-errors
// --embed-dir=...) whose whole content is the single line
// '#include "../../c-c++-common/cpp/embed-15.c"'. SafeC has no
// preprocessor, no #include of C code and no #embed, and the
// included c-c++-common file is itself built from #embed of
// magna-carta.txt (17893 bytes, outside the C source tree), so
// nothing translatable remains.
fn main() -> i32 {
    return 0;
}
