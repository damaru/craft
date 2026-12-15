// expect: E310 line 6
// The other direction: an item result in expression position is E310.
comptime fn decl() -> decl {
    return quote { const Q: i32 = 1; };
}
fn main() -> i32 { return decl(); }
