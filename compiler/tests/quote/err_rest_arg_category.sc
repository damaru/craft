// q: Q167
// expect: E605 line 8 col 14
comptime fn m(xs: ...type) -> token {
    return quote { 0 };
}

fn main() -> i32 {
    return m(1);
}
