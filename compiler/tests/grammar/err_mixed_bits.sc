// xfail: ported prototype case; parser gap recorded for the M1c fix batch
// expect: E108 line 3
fn main() -> i32 {
    const r = a | b & c;
    return 0;
}
