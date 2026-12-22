// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/20010114-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: float -> f32; the function-static TWO23 becomes a local var
// c-note: (item-level float consts are E603 compile-time float) cast from f64;
// c-note: x is var because it is updated.
// c-note: __builtin_fabs(x) is written fabs(x as f64) via an extern fabs; all
// c-note: float literals carry as f32 casts.
extern "C" {
    fn exit(code: i32) -> void;
    fn abort() -> void;
    fn fabs(x: f64) -> f64;
}
fn rintf(var x: f32) -> f32 {
    var TWO23: f32 = 8388608.0 as f32;
    if (fabs(x as f64) < (TWO23 as f64)) {
        if (x > (0.0 as f32)) {
            x += TWO23;
            x -= TWO23;
        } else if (x < (0.0 as f32)) {
            x = TWO23 - x;
            x = -(x - TWO23);
        }
    }
    return x;
}
fn main() -> i32 {
    if (rintf((-1.5) as f32) != ((-2.0) as f32)) {
        abort();
    }
    exit(0);
    return 0;
}
