// expect: E499 line 3
fn main() -> i32 {
    select { r = c.recv() => { } }
    return 0;
}
