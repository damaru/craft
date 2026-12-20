// mode: run
// q: Q100
// A closure parameter with no written type is inferred from how the body
// uses it; the body of `cl` constrains `x` through `+ 1` (i32 default).
fn main() -> i32 {
    const cl = (x) => x + 1;
    return cl(1) - 2;
}
