// expect: E016 line 11 col 16
// q: Q84
// A capturing closure cannot be a plain function pointer: the capture set is
// non-empty while the expected type is `(i32) -> i32`.
fn run(g: (i32) -> i32) -> i32 {
    return g(1);
}

fn main() -> i32 {
    const n: i32 = 5;
    return run((x: i32) => x + n);
}
