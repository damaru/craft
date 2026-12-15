// q: Q152 Q167
fn zero() -> i32 { return 7; }

comptime fn call0(f: token, args: ...expr) -> token {
    return quote { $f($args) };
}

fn main() -> i32 {
    return call0(zero);
}
