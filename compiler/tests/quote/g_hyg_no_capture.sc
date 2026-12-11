// q: Q58
// xfail: expression-level hygiene is not wired: the quote-local `const t` resolves in the caller scope, shadows the caller's `t` and reports E201
fn @wrap(x: token) -> token {
    return quote {
        {
            const t: i32 = 1;
            $x + t
        }
    };
}

fn main() -> i32 {
    const t: i32 = 40;
    return wrap(t);
}
