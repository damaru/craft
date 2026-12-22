// mode: run
// exit: 4
// q: Q84 Q123
// An owned environment makes a heap closure of type `own((i32) -> i32)`;
// the written list uses the value form `s`, which an own closure accepts.
struct S { a: i32 }

fn main() -> i32 {
    const s: S = S { a: 1 };
    const f: own((i32) -> i32) = (x: i32) use [s] -> i32 => s.a + x;
    return f(3);
}
