// mode: run
// exit: 6
// q: Q84 Q123
// A shared capture makes a stack closure of type `ref((i32) -> i32)`: the
// written list uses `&n` and the body only reads `n`.
fn main() -> i32 {
    var n: i32 = 5;
    const f: ref((i32) -> i32) = (x: i32) use [&n] -> i32 => x + n;
    return f(1);
}
