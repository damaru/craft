// dump: sir
// q: Q84
// A capture list with several entries (one shared borrow, one by-value copy)
// overrides the implicit capture analysis entry by entry.
struct S { a: i32 }

fn main() -> i32 {
    var n: i32 = 4;
    const s: S = S { a: 2 };
    const f: ref((i32) -> i32) = (x: i32) use [&n, s] -> i32 => x + n + s.a;
    return f(1);
}
