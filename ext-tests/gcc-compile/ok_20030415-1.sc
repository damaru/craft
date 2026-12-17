// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20030415-1.c
// tags: portable c89 needs-libc
// c-note: the dg gnu89 option line is dropped; fabs comes from
// c-note: cinclude math.h (double in, double out) and its result is
// c-note: cast back to float.
use io = cinclude("math.h");
fn g(f: f32) -> f32 {
    return io.fabs(f as f64) as f32;
}
