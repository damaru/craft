// expect: E512 line 7
// q: Q85
// M4b B23: a `for` over a `TY_PARAM` with no `Iterator`/`IntoIter` constraint
// in scope is E512.
fn sum(I: type, it: I) -> i32 {
    var s: i32 = 0;
    for v in it { s = s + 1; }
    return s;
}

fn main() -> i32 { return 0; }
