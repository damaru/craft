// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/pr72824.c
// tags: portable c99 needs-libc gcc-ext
// c-note: static inline dropped; __builtin_copysignf maps to an
// c-note: extern "C" copysignf from libm; -0.f is spelled -0.0.
extern "C" {
    fn abort() -> void;
    fn copysignf(x: f32, y: f32) -> f32;
}
fn foo(x: ptr f32, value: f32) -> void {
    unsafe {
        var i1: i32 = 0;
        while (i1 < 32) {
            x[(i1 as usize)] = value;
            i1 += 1;
        }
    }
}
fn main() -> i32 {
    var x: [32]f32 = [0.0, ..];
    var nz: f32 = -0.0;
    foo((&x[0]) as ptr f32, nz);
    var cs: f32 = copysignf(1.0, x[3]);
    if (cs != (-1.0 as f32)) {
        abort();
    }
    return 0;
}
