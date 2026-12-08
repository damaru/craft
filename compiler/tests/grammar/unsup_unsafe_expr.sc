// expect: E499 line 3
fn main() -> i32 {
    const x = unsafe { f(); };
    return 0;
}
