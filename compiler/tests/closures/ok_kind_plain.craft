// mode: run
// exit: 4
// q: Q123
// A capture-free literal is a plain function value `(i32) -> i32`; it can be
// named through that type and called.
fn add_one(x: i32) -> i32 {
    return x + 1;
}

fn main() -> i32 {
    const f: (i32) -> i32 = (x: i32) -> i32 => x + 1;
    return f(3);
}
