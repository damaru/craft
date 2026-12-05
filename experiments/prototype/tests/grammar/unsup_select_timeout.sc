// expect: E499 line 3
fn main() -> i32 {
    select { timeout(5) => { } }
    return 0;
}
