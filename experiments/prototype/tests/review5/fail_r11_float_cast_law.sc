// expect: fail fc
// counter: 9223372036854775807
// R5-11 (spec 4.8, 14.2, Q34): (x as f64) as i64 traps at INT64_MAX (2^63 is out of i64 range), so the law fails there
law fc over i64 {
    (x as f64) as i64 == x
}
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    return argc - 1;
}
