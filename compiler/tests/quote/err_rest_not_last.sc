// q: Q167
// expect: E117 line 3 col 15
comptime fn m(xs: ...token, y: token) -> token {
    return quote { $y };
}

fn main() -> i32 {
    return 0;
}
