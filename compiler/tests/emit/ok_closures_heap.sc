// exit: 0
// q: Q18 Q60 Q61 Q72 Q194
// Owned and GC heap closures with by-value captures (M6 closure lowering).

struct S { a: i32 }

fn make_own(v: i32) -> own((i32) -> i32) {
    const s: S = S { a: v };
    return (x: i32) use [s] -> i32 => s.a + x;
}

fn main() -> i32 {
    const f: own((i32) -> i32) = make_own(10);
    if f(32) != 42 { return 1; }
    const k: i32 = 7;
    const g: gc((i32) -> i32) = (x: i32) use [k] -> i32 => x + k;
    if g(5) != 12 { return 2; }
    return 0;
}
