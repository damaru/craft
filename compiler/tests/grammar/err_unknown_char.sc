// expect: E100 line 4
fn main() -> i32 {
    const x: i32 = 1;
    const y: i32 = x ` 2;
    return 0;
}
