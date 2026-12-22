// expect: E018 line 6 col 48
// q: Q84
// `^n` is an exclusive capture and does not fit a shared (ref) closure.
fn main() -> i32 {
    var n: i32 = 0;
    const f: ref((i32) -> i32) = (x: i32) use [^n] -> i32 => { n = x; n };
    return 0;
}
