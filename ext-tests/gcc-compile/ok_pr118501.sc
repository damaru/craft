// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr118501.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_copysign is rewritten as an extern "C" copysign
// c-note: declaration (math.h).
struct s1 {
    data: [2]f64
}
extern "C" {
    fn copysign(x: f64, y: f64) -> f64;
}
fn h(t: f64, z_: s1) -> f64 {
    return z_.data[1] * copysign(1.0, t);
}
