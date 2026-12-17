// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/921124-1.c
// tags: portable c89 needs-libc
// c-note: K&R f/g normalized to typed params; implicit-int x in f is
// c-note: i32. The empty strings are a c_char array because a str
// c-note: literal does not coerce to a SafeC fn ptr const c_char.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

fn f(x: i32, d1: f64, d2: f64, d3: f64) -> i32 {
    return x;
}
fn g(b: ptr const c_char, s: ptr const c_char, x: f64, y: f64, i: i32, j: i32) -> void {
    if (x != 1.0 || y != 2.0 || i != 3 || j != 4) { abort(); }
}
fn main() -> i32 {
    var es: [1]c_char = [0];
    g((&es[0]) as ptr const c_char, (&es[0]) as ptr const c_char, 1.0, 2.0, f(3, 0.0, 0.0, 0.0), f(4, 0.0, 0.0, 0.0));
    exit(0);
    return 0;
}
