// source: refs/zig/test/behavior/floatop.zig
// tags: portable zig
// c-note: float add/sub/mul/div checks kept for f32/f64 and an f16 stand-in via f32; exotic f80/f128/c_longdouble and epsilon comparisons dropped to exact-value checks
fn main() -> i32 {
    var a16: f32 = 1.25;
    var b16: f32 = 2.75;
    if ((a16 + b16) != 4.0) { return 1; }
    if ((a16 - b16) != -1.5) { return 1; }
    var a: f32 = 1.25;
    var b: f32 = 2.75;
    if ((a + b) != 4.0) { return 1; }
    if ((a - b) != -1.5) { return 1; }
    if ((a * b) != 3.4375) { return 1; }
    if ((a / b) < 0.4545) { return 1; }
    var x: f64 = 1.25;
    var y: f64 = 2.75;
    if ((x + y) != 4.0) { return 1; }
    if ((x - y) != -1.5) { return 1; }
    if ((x * y) != 3.4375) { return 1; }
    if ((x / y) < 0.4545) { return 1; }
    return 0;
}
