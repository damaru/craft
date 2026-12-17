// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20000319-1.c
// tags: portable c99 gcc-ext
// c-note: the zero-length member boom[0] is widened to [1]c_long
// c-note: (indexing a [0] member is E300 in SafeC).
struct foo {
    x: c_long,
    y: c_char,
    boom: [1]c_long
}
