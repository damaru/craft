// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/20000207-2.c
// tags: portable needs-cpp
// c-note: dg-do preprocess; tests unary plus in #if. Nothing but
// preprocessor conditionals and #error remains — nothing survives.
// #if !(+1): +1 is 1, !(+1) is 0 -> false -> #error Error does NOT fire.
// #if !+1:   +1 is 1, !+1 is 0 -> false -> #error Error does NOT fire.
// #if +1:    +1 is nonzero -> true -> #else fires -> #error Error does NOT fire.
// All three dg-bogus #error lines are expected silent, so no output.
// skip: all three #if blocks resolve by hand and every #error Error is dg-bogus; no translatable content remains.