// mode: run
// exit: 13
// q: Q84 Q123
// Calling through a closure value of each kind: the callee type comes from
// the closure value, not from a named function.
fn apply(g: ref((i32) -> i32), x: i32) -> i32 {
    return g(x);
}

fn main() -> i32 {
    var n: i32 = 5;
    const f: ref((i32) -> i32) = (x: i32) use [&n] -> i32 => x + n;
    const a: i32 = f(1);
    const b: i32 = apply(f, 2);
    return a + b;
}
