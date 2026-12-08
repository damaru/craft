// xfail: ported prototype case; parser gap recorded for the M1c fix batch
// expect: E114 line 3
fn main() -> i32 {
    f([]);
    return 0;
}
