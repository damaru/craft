// expect: E505 line 15
// q: Q94
// One generic `where Ord(T)` function used with i32 (fine) and f64 (E505):
// the same file proves the integer path checks and the float path fails.
fn max2(T: type, a: T, b: T) -> T where Ord(T) {
    return a;
}

fn main() -> i32 {
    var a: i32 = 1;
    var b: i32 = 2;
    var m: i32 = max2(i32, a, b);
    var x: f64 = 1.0;
    var y: f64 = 2.0;
    var n: f64 = max2(f64, x, y);
    return m;
}
