// xfail: ported prototype case; error cascade/position differs from the prototype
// expect: E114 line 5
fn main() -> void {
    match 1 {
        1 => { }
        default if 1 == 1 => { }
    }
}
