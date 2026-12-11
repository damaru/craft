fn triple(x: i32) -> i32 {
    return x * 3;
}

pub fn @thrice(x: token) -> token {
    return quote { triple($x) };
}
