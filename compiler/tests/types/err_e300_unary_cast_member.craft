// expect: E300 line 8 col 18
// ISS-199: `-x.y as i32` is `(-x.y) as i32` (language.md §7.1): the prefix
// minus sees the u8 field, not its i32 cast result, so it is E300.  Under
// the old postfix-loop parse it was `-(x.y as i32)` and would type-check.
struct S { y: u8 }
fn main() -> i32 {
    var s: S = S { y: 1 };
    var n: i32 = -s.y as i32;
    return n;
}
