// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr43164.c
// tags: portable c89
// c-note: the zero-width bit-field int:0 in S0 is dropped (plain
// c-note: field rewrite); no sizeof/layout of S0 is observed by the
// c-note: test, which only constructs and returns an S1.
struct S0 {
    f0: c_uchar
}
struct S1 {
    f0: S0
}
fn func_34() -> S1 {
    var l_221: S1 = S1 { f0: S0 { f0: 1 as c_uchar } };
    return l_221;
}
