// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/compound-literal-2.c
// tags: portable c99
// c-note: &(float){x} becomes the address of a named local temporary
// c-note: holding x. The bodiless f prototype becomes an extern "C"
// c-note: declaration.
extern "C" {
    fn f(p: ptr f32) -> i32;
}
fn g(x: f32) -> i32 {
    var tmp: f32 = x;
    return f((&tmp) as ptr f32) + f((&x) as ptr f32);
}
