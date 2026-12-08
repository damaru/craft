// xfail: ported prototype case; parser gap recorded for the M1c fix batch
// expect: E114 line 4
fn main() -> i32 {
    select {
        c.recv() => f();
    }
    return 0;
}
