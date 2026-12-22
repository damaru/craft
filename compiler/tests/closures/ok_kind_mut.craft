// mode: run
// exit: 3
// q: Q84 Q123
// An exclusive capture makes a stack closure of type `mut((i32) -> i32)`;
// the written list uses `^n` and the body writes `n`.
fn main() -> i32 {
    var n: i32 = 0;
    const f: mut((i32) -> i32) = (x: i32) use [^n] -> i32 => { n = x; n };
    return f(3);
}
