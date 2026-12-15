pub comptime fn bad(x: token) -> token {
    return quote { nope($x) };
}
