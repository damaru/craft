// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/num-sign.c
// tags: portable needs-cpp
// skip: a dg-do preprocess test (traditional cpp, 32-bit target) whose whole content is two #if probes on the literal 0xffffffffffffffff (signed unless suffixed U, so >= 0 is false and the unsigned form <= 0 is false); both guarded #error bodies are dg-bogus, so hand-resolving the #ifs leaves no translatable SafeC content.
