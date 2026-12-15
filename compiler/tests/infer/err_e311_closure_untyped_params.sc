// expect: E311 line 4 col 19
// The block body's `return x` resolves the closure result, leaving `y` free.
fn main() -> i32 {
    const f = (x, y) => { return x; };
    return 0;
}
