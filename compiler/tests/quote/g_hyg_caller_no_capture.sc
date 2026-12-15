// q: Q58
// A name written in a quote resolves at the definition site (Q152): the
// quote's `K` is the `comptime fn` body's `K: i32`, never the caller's `K: u8`.
comptime fn k() -> token {
    const K: i32 = 1;
    return quote { K };
}

fn main() -> i32 {
    const K: u8 = 2;
    return k();
}
