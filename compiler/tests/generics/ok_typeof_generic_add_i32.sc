// mode: run
// q: Q199
fn add(T: type, a: T, b: T) -> typeof(a + b) where Add(T) {
    return a + b;
}

fn main() -> i32 {
    var x: i32 = 2;
    var y: i32 = 3;
    var r: i32 = add(i32, x, y);
    if r != 5 { return 1; }
    return 0;
}
