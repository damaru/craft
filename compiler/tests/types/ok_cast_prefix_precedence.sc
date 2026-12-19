// mode: run
// exit: 0
// q: Q134
// ISS-199: `as` (level 3) binds looser than the prefix operators (level 2), so
// `-1 as u8` is `(-1) as u8` and yields 255, not `-(1 as u8)` (language.md
// §7.1, grammar.md §2.8).  The parser had `as` in the postfix loop, so every
// prefix operator wrapped it instead.
struct S { y: i32 }

fn main() -> i32 {
    var a: u8 = -1 as u8;
    var b: i32 = -1 as i32;
    if a != 255 { return 1; }
    if b != -1 { return 2; }
    // The same grouping through `!`, `&`, `*` and a postfix member.
    var t: bool = true;
    var q: u8 = !t as u8;
    if q != 0 { return 3; }
    var x: i32 = 7;
    var r: i64 = 0;
    unsafe {
        var p: ptr i32 = &x as ptr i32;
        r = *p as i64;
    }
    if r != 7 { return 4; }
    var s: S = S { y: -5 };
    var n: i32 = -s.y as i32;
    if n != 5 { return 5; }
    return 0;
}
