// xfail: ported prototype case; parser gap recorded for the M1c fix batch
// expect: E104 line 3
fn main() -> i32 {
    when (1 == 1) { f(]; }
    return 0;
}
