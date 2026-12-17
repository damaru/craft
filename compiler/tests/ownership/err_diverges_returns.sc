// q: Q149
// Q149: a function declared `diverges` whose body has a reachable return is
// E019, and the diagnostic names a path to the exit.
// expect: E019 line 6
// note: E019 line 8
fn bad(n: i32) diverges {
    if n > 0 {
        return;
    }
    trap("x");
}

fn main() -> i32 {
    return 0;
}
