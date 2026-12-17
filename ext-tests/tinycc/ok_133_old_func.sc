// source: refs/tinycc/tests/tests2/133_old_func.c
// tags: portable c89 needs-libc
// run: 4 30
// run: 4 30
// run: 1
// c-note: K&R definitions are normalized to typed params. The
// c-note: func3/func4 prototype-scope struct p redefinitions (empty
// c-note: bodies, never called) are dropped, and fy/func are defined
// c-note: before main instead of via forward/local declarations.
use io = cinclude("stdio.h");
fn fx(x: f32) -> f32 {
    return (2.0 * (x as f64)) as f32;
}
fn fy(x: f32) -> f32 {
    return (3.0 * (x as f64)) as f32;
}
fn func(a: f32) -> void {
    io.printf("%g\n", a as f64);
}
fn main() -> i32 {
    io.printf("%g %g\n", fx(2.0 as f32) as f64, fy(10.0 as f32) as f64);
    io.printf("%g %g\n", fx(2.0 as f32) as f64, fy(10.0 as f32) as f64);
    func(1.0 as f32);
    return 0;
}
