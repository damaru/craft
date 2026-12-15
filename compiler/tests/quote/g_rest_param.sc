// q: Q167
fn add(a: i32, b: i32) -> i32 { return a + b; }

comptime fn callall(args: ...expr) -> token {
    return quote { add($args) };
}

fn main() -> i32 {
    return callall(1, 2);
}
