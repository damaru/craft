// mode: run
// exit: 5
// q: Q123
// A capture-free closure literal is passed where a plain function type is
// expected; the literal coerces to `(i32) -> i32` and is called as `g`.
fn run(g: (i32) -> i32) -> i32 {
    return g(4);
}

fn main() -> i32 {
    return run((x: i32) => x + 1);
}
