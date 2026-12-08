// expect: E499 line 3
fn main() -> i32 {
    const x = { f(); };
    return 0;
}
