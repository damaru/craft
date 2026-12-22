// comptime fn head: the canonical compile-time declaration, checked and
// expanded exactly as `fn @` was (ISS-217).
// mode: run
// exit: 0
comptime fn twice(x: i32) -> i32 { return quote { $x + $x }; }

fn main() -> i32 {
    const n: i32 = twice(21);
    if n != 42 { return 1; }
    return 0;
}
