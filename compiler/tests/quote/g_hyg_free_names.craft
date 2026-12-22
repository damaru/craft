// Literal names a quote writes are private to the expansion (Q152): two
// expansions of the same macro can each declare `tmp`, and the closure
// parameter the quote writes cannot capture the caller's `item`.
// q: Q58 Q152
comptime fn mk_const() -> token {
    return quote {
        {
            const tmp: i32 = 1;
            tmp
        }
    };
}

comptime fn mk_fn() -> token {
    return quote { (item) => { item + 1 } };
}

fn main() -> i32 {
    const tmp: i32 = 40;
    const item: u8 = 7;
    const a = mk_const();
    const b = mk_const();
    const f = mk_fn();
    return a + b + f(tmp);
}
