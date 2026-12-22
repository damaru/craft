// expect: E014 line 7 col 48
// q: Q84 Q10 Q11
// A value form cannot satisfy a borrow entry in an own closure: `&n` is a
// shared borrow and an own closure captures by value only.
fn main() -> i32 {
    var n: i32 = 0;
    const f: own((i32) -> i32) = (x: i32) use [&n] -> i32 => x + n;
    return 0;
}
