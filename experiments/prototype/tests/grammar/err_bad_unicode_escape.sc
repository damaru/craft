// expect: E100 line 3
fn main() -> i32 {
    const c: i32 = '\u{D800}';
    return 0;
}
