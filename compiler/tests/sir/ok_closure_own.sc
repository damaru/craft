// dump: sir
// q: Q84 Q123
// An owned environment makes an `own` closure: the captured value moves into
// the closure rvalue as a by-value capture.
struct S { a: i32 }

fn main() -> i32 {
    const s: S = S { a: 1 };
    const f: own((i32) -> i32) = (x: i32) use [s] -> i32 => s.a + x;
    return f(3);
}
