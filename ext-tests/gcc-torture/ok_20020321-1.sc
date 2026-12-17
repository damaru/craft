// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020321-1.c
// tags: portable c89
// c-note: null void* arguments are null; the float argument 1 becomes 1.0.
fn g(a: ptr void, b: ptr void, e: i32, c: i32, d: f32) -> f32 {
    return d;
}
fn f(a: ptr void, b: ptr void, c: i32, d: f32) -> f32 {
    return g(a, b, 0, c, d);
}
fn main() -> i32 {
    f(null, null, 1, 1.0);
    return 0;
}
