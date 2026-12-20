// Scoped capabilities `using (...)` clause on function declarations.
// mode: check

fn add_with_cap(x: i32) -> i32 using (bias: i32) {
    return x + bias;
}

fn main() -> i32 {
    const r: i32 = add_with_cap(40, 2);
    if r != 42 { return 1; }
    0
}
