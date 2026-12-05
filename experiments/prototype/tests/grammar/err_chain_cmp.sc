// expect: E106 line 4
fn main() -> i32 {
    const a: i32 = 1;
    if 0 < a < 2 {
        return 1;
    }
    return 0;
}
