// xfail: ported prototype case; parser gap recorded for the M1c fix batch
// expect: E106 line 3
fn main() -> i32 {
    const b = 1 == 1 == true;
    return 0;
}
