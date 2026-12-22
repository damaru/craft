// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr97243.c
// tags: portable c99 gcc-ext needs-cpp
// c-note: the dg -fipa-modref/-fipa-icf options are dropped
// c-note: (harness optimisation flags); both functions keep
// c-note: their identical C bodies.
fn fma_test1(a: f32, b: f32, c: f32) -> f32 {
    var x: f32 = (a * b) + c;
    return x;
}
fn fma_test2(a: f32, b: f32, c: f32) -> f32 {
    var x: f32 = (a * b) + c;
    return x;
}
