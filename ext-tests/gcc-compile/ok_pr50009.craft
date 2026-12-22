// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr50009.c
// tags: portable c89 gcc-ext
// c-note: the flexible array member b[] is widened to [1]c_short
// c-note: (a [0] member cannot be indexed); the packed attribute
// c-note: is dropped since no layout or sizeof use observes it.
struct S {
    a: c_short,
    b: [1]c_short
}
