// expect: E114 line 4
fn main() -> i32 {
    select {
        => { }
    }
    return 0;
}
