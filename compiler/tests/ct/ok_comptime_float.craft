// Deterministic IEEE-754 floating-point in comptime fn (comptime-floating-point-support).
// mode: run
// exit: 0
pragma(comptime_float);

comptime fn compute(x: f64) -> f64 {
    return (x * 2.0 + 1.5) / 2.0;
}

fn main() -> i32 {
    const r: f64 = compute(3.0);
    if r < 3.74 || r > 3.76 { return 1; }
    0
}
