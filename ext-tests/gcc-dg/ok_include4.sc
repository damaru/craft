// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/include4.c
// tags: portable needs-cpp
// skip: preprocess-only test whose whole content is three #include lines relying on greedy preprocessing-token formation and macro expansion inside unterminated <...> include names ('#include <stddef.h' with h defined as 'h>', '#include <foo' with foo defined as 'stddef.h>', '#include <foo /* > */'), plus #define/#undef. SafeC has no preprocessor, no macro expansion and no #include directive, so no translatable content remains.
