// q: Q113 Q152
// A splice in binder position is a spliced binder (Q152): `($n)` and the
// `$n` uses in the body bind to each other and to nothing at the call site.
comptime fn mk(n: token) -> token {
    return quote {
        (($n) => { $n + 1 })(41)
    };
}

fn main() -> i32 {
    return mk(item);
}
