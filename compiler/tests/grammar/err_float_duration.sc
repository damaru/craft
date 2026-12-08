// xfail: ported prototype case; parser gap recorded for the M1c fix batch
// expect: E101 line 3
fn main() -> i32 {
    const x: f64 = 1.5s;
    return 0;
}
