pub fn @twice(x: token) -> token {
    return quote { $x + $x };
}
