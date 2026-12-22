// q: Q58
// The quote's own `const t` is private to the expansion (Q152): it does
// not shadow the caller's `t`, and the spliced `$x` still means the caller's.
comptime fn wrap(x: token) -> token {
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
