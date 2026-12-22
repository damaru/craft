// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20040209-1.c
// tags: portable c89 needs-libc
// c-note: return conversion to int sequenced as explicit casts.
extern "C" {
    fn ceilf(x: f32) -> f32;
}
fn foo(x: f32) -> i32 {
    return (ceilf(x) as f64) as i32;
}
