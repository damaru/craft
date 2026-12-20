// source: refs/c-testsuite/tests/single-exec/00123.c
// tags: portable c89
// review: ok
// c-note: C's x < 1 converts the int 1 to double; SafeC has no implicit
// conversions, so the literal is written 1.0
var x: f64 = 100.0;
fn main() -> i32 { unsafe {
    return (x < 1.0) as i32;
} }
