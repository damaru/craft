// A literal name in a quote resolves at the definition site only (Q152): the
// caller's local `outer` is not visible to the quote, so there is nothing to
// capture and the name is unresolved.
// expect: E200 line 7 col 20
// q: Q152
comptime fn m() -> token {
    return quote { outer };
}

fn main() -> i32 {
    const outer: i32 = 3;
    return m();
}
