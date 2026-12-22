// mode: run
// exit: 30
// q: Q84 Q10 Q11
// §10.6/Q84: a shared stack closure captures read places by shared borrow,
// an exclusive stack closure captures written places by exclusive borrow (and
// the rest shared), and `own`/`gc` closures capture by value (copy or move).
// Explicit capture lists select the same modes entry by entry.
struct S { a: i32 }

fn explicit_lists() -> i32 {
    var n: i32 = 5;
    var m: i32 = 6;
    const s: S = S { a: 1 };
    const fr: ref((i32) -> i32) = (x: i32) use [&n] -> i32 => x + n;
    const fm: mut((i32) -> i32) = (x: i32) use [^m] -> i32 => { m = x; m };
    const fo: own((i32) -> i32) = (x: i32) use [s] -> i32 => x + s.a;
    return fr(1) + fm(2) + fo(3);
}

fn implicit_modes() -> i32 {
    var k: i32 = 7;
    var n: i32 = 5;
    const s: S = S { a: 1 };
    const fc: ref((i32) -> i32) = (x: i32) -> i32 => x + k;
    const fs: ref(() -> i32) = () -> i32 => { const r = &s; r.a };
    const fg: gc((i32) -> i32) = (x: i32) use [k] -> i32 => x + k;
    return fc(1) + fs() + fg(2);
}

fn main() -> i32 { return explicit_lists() + implicit_modes(); }
