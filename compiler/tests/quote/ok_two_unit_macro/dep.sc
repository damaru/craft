pub comptime fn twice(x: token) -> token {
    return quote { $x + $x };
}
