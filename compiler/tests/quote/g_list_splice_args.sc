// q: Q152 Q167
fn add(a: i32, b: i32) -> i32 { return a + b; }

comptime fn call(f: token, args: ...expr) -> token {
    return quote { $f($args) };
}

fn main() -> i32 {
    return call(add, 1, 2);
}
