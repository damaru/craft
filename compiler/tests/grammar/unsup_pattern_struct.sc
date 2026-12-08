// expect: E499 line 3
fn main() -> i32 {
    match a { P { x, .. } => { } }
    return 0;
}
