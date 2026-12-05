// expect: E114 line 5
fn main() -> void {
    match 1 {
        1 => { }
        default if 1 == 1 => { }
    }
}
