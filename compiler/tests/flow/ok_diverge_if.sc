// q: Q149 Q83
// xfail: a diverging call in an if branch does not suppress the value obligation (internal E399)
fn g(b: bool) -> i32 {
    return if b { 1 } else { trap("boom") };
}
