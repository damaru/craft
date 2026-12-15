fn helper(x: i32) -> i32 {
    return x;
}

pub comptime fn wrap(x: token) -> token {
    return quote { helper($x) };
}
