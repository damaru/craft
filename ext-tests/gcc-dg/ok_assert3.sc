// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/assert3.c
// tags: portable needs-cpp
// skip: a dg-do preprocess test of GCC command-line -A assertion syntax (-A abc=def, -A abc(ghi), "-Aabc = jkl", -A abc=mno, -A -abc=mno) whose whole file is a single #if testing #abc(def)/#abc(ghi)/#abc(jkl) true and #abc(mno) false with the #error body expected silent; the -A assertions are supplied by the gcc command line, not the source, SafeC has no preprocessor assertions, and there is no code, so nothing translatable remains.
