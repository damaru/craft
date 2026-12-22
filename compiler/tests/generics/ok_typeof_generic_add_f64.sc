// mode: run
// q: Q199
fn add(T: type, a: T, b: T) -> typeof(a + b) where Add(T) {
    return a + b;
}

fn main() -> i32 {
    var x: f64 = 1.5;
    var y: f64 = 2.5;
    var r: f64 = add(f64, x, y);
    if r < 3.9 || r > 4.1 { return 1; }
    return 0;
}
