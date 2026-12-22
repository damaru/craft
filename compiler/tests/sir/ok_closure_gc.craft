// dump: sir
// q: Q84 Q123
// A GC environment makes a `gc` closure: the captured value moves into the
// closure rvalue, and the closure type is `gc((A) -> R)`.
struct S { a: i32 }

fn main() -> i32 {
    const s: S = S { a: 1 };
    const f: gc((i32) -> i32) = (x: i32) use [s] -> i32 => s.a + x;
    return f(3);
}
