// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr68390.c
// tags: portable c99 needs-libc gcc-ext
// c-note: __attribute__((noinline)) dropped; the variadic and
// c-note: function-pointer indirection is concretised: direct drops
// c-note: its unused ... and broken calls direct directly (the only
// c-note: indirect call in the test).
extern "C" {
    fn abort() -> void;
}
fn direct(x: i32) -> f64 {
    return ((x * x) as f64);
}
fn broken(v: i32) -> f64 {
    return direct(v);
}
fn main() -> i32 {
    var d1: f64 = 0.0;
    var i: i32 = 2;
    d1 = broken(i);
    if (d1 != ((i * i) as f64)) {
        abort();
    }
    return 0;
}
