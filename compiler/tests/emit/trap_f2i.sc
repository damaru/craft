// trap: float to integer conversion
fn main() -> i32 {
    var f: f64 = 1.0e300;
    return f as i32;
}
