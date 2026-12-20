// Runtime test for std/math: exact operations, transcendentals, predicates
// and deterministic reductions.
use m = include(std/math.sc);

pub fn main() -> i32 {
    if m.sin(0.0) != 0.0 { return 1; }
    if m.cos(0.0) != 1.0 { return 2; }
    if m.sqrt(9.0) != 3.0 { return 3; }
    if m.floor(2.75) != 2.0 { return 4; }
    if m.ceil(2.25) != 3.0 { return 5; }
    if m.fabs(-4.5) != 4.5 { return 6; }
    if m.fma(2.0, 3.0, 4.0) != 10.0 { return 7; }
    if m.pow(2.0, 10.0) != 1024.0 { return 8; }
    if m.exp(0.0) != 1.0 { return 9; }
    if m.log(1.0) != 0.0 { return 10; }
    if m.hypot(3.0, 4.0) != 5.0 { return 11; }
    if !m.is_nan(0.0 / 0.0) { return 12; }
    if m.is_inf(1.0) { return 13; }
    if !m.is_finite(2.0) { return 14; }
    var xs: [4]f64 = [1.0, 2.0, 3.0, 4.0];
    if m.sum(xs[..]) != 10.0 { return 15; }
    if m.dot(xs[..], xs[..]) != 30.0 { return 16; }
    return 0;
}
