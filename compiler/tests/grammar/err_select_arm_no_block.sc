// xfail: ported prototype case; error cascade/position differs from the prototype
// expect: E114 line 4
fn main() -> i32 {
    select {
        c.recv() => f();
    }
    return 0;
}
