// q: Q84 Q123
// A box-ed closure literal reaches the own-closure typing: `box` wraps the
// literal in an owned environment and the result is called like a closure.
struct S { a: i32 }

fn main() -> i32 {
    const s: S = S { a: 1 };
    const f: own((i32) -> i32) = box((x: i32) => s.a + x);
    return f(3);
}
