// xfail: ported prototype case; parser gap recorded for the M1c fix batch
// expect: E105 line 3
fn main() -> i32 {
    if f(x) { a: 1 } { return 1; }
    return 0;
}
