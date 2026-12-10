// expect: E018 line 7 col 45
// q: Q84
// The written list is empty while the body reads the outer `n`; every outer
// place the body uses must be listed.
fn main() -> i32 {
    const n: i32 = 5;
    const f = (x: i32) use [] -> i32 => x + n;
    return 0;
}
