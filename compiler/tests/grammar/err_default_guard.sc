// xfail: ported prototype case; parser gap recorded for the M1c fix batch
// expect: E114 line 5
fn main() -> void {
    match 1 {
        1 => { }
        default if 1 == 1 => { }
    }
}
