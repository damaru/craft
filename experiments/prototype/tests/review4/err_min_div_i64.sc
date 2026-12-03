// expect: MIN / -1
// R4-04 (spec 7.1): the i64 minimum divided by -1 is rejected at compile time
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    const m: i64 = -9223372036854775808;
    const n: i64 = -1;
    var r: i64 = m / n;
    return argc + (r as i32);
}
