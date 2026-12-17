// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/930603-1.c
// tags: portable c89 needs-libc
// c-note: K&R parameters normalized (fx takes f32); the float
// c-note: expression is evaluated in f64 as in C and converted to f32
// c-note: on return; helpers are defined before main.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn fx(x: f32) -> f32 {
    return (1.0 + 3.0 / (2.302585093 * (x as f64))) as f32;
}
fn inita() -> f32 {
    return 3.0;
}
fn initc() -> f32 {
    return 4.0;
}
fn f() -> void {
}
fn main() -> i32 {
    var a: f32 = 0.0;
    var b: f32 = 0.0;
    var c: f32 = 0.0;
    a = inita();
    c = initc();
    f();
    b = fx(c) + a;
    f();
    if (a != 3.0 || (b as f64) < 4.3257 || (b as f64) > 4.3258 || c != 4.0) {
        abort();
    }
    exit(0);
    return 0;
}
