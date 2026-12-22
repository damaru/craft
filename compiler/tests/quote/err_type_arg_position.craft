// q: Q167
// expect: E200 line 13 col 22
// A `T: type` argument is handed to the checker as SYNTAX: the fragment is
// re-lexed from the call site.  A diagnostic raised while that fragment is
// elaborated must cite where the user wrote it, not the synthetic source the
// compiler lexed it into.  This pins ISS-141: the span is copied (so adding a
// file cannot invalidate it) and position-padded, so line and column survive.
comptime fn k(x: type) -> i32 {
    return quote { 1 };
}

fn main() -> i32 {
    const r: i32 = k(Nope);
    return r;
}
