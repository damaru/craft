// mode: run
// exit: 16
// q: Q84
// Implicit capture: no written list, so each literal's kind comes from the
// capture analysis, and the declared type must therefore be the matching
// closure type, not a plain function pointer (E016).
struct S { a: i32 }

fn main() -> i32 {
    const k: i32 = 5;
    var n: i32 = 0;
    const s: S = S { a: 1 };
    const p: own(i32) = box(7);
    const fc: ref((i32) -> i32) = (x: i32) -> i32 => x + k;
    const fm: mut((i32) -> i32) = (x: i32) -> i32 => { n = x; n };
    const fs: ref(() -> i32) = () -> i32 => { const r = &s; r.a };
    const fv: own(() -> i32) = () -> i32 => *p;
    return fc(1) + fm(2) + fs() + fv();
}
