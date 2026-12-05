// expect: E114 line 5
fn main() -> void {
    match 1 {
        1 => f()
        default => { }
    }
}
