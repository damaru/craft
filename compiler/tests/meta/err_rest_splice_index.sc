// expect: E604 line 7 col 20
// q: Q167
// ISS-669(b): an element index of a rest parameter past the end is E604 at
// the splice, naming the index and the slice length; the compile fails, so
// the macro never expands to the missing argument.
macro bad(xs: ...expr) -> expr {
    return quote { $xs[2] };
}

fn main() -> i32 {
    return bad(1, 2);
}
