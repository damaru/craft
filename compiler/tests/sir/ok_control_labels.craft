// dump: sir
// q: Q24
// Labelled loops: break and continue target the named loop.
fn labels(n: i32) -> i32 {
    var s: i32 = 0;
    outer: while s < n {
        s += 1;
        inner: while s < 10 {
            if s == 3 { continue outer; }
            if s == 5 { break outer; }
            if s == 7 { break inner; }
            s += 2;
        }
    }
    return s;
}
