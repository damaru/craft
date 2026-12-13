// q: SY-H6
fn apply(f: (i32) -> i32, x: i32) -> i32 { return f(x); }
fn one(x: i32) -> i32 { return x; }
fn main() -> i32 {
    const a: i32 = apply((x: i32) -> i32 => x + 1, 1);
    const b: i32 = apply(one, 1);
    const v: [2]i32 = [1, 2];
    return a + b + one([1, 2][0]) + v[0];
}
