// q: Q203
pragma(fp(contract));
pub fn mix(x: f64) -> f64 { return x * 1.25 + 0.5; }
pub fn base(T: type)() -> i32 { return 17; }
fn main() -> i32 {
    const k: i32 = base(i32);
    const d: f64 = mix(2.0);
    if k != 17 { return 1; }
    if d < 3.0 { return 2; }
    return 0;
}
