// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr107879.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the noipa attribute and the volatile qualifiers are
// c-note: dropped; *y is written through a local ptr copy in
// c-note: unsafe; the missing return in main is added.
extern "C" {
    fn abort() -> void;
}
fn foo_fn(y: ptr f64) -> f64 {
    var ph: i32 = 0;
    var vf: f64 = 1.0;
    var factor: f64 = vf;
    var x: f64 = (0.0 - (ph as f64)) * factor;
    var yp: ptr f64 = y;
    unsafe {
        if (x == 0.0) {
            *yp = 1.0;
        } else {
            *yp = 1.0 / x;
        }
    }
    var w: f64 = 2.0 * x / factor;
    var omww: f64 = 1.0 - w;
    return if (omww > 0.0) { omww } else { 0.0 };
}
fn main() -> i32 {
    var y: f64 = 42.0;
    if (foo_fn((&y) as ptr f64) != 1.0) {
        abort();
    }
    return 0;
}
