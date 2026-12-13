// expect: E114 line 3
fn main() -> i32 {
    const x: i32 = when (true) { 1 };
    return x;
}
