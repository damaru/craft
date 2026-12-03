// trap: float to integer conversion out of range or NaN
// R4-03 (spec 4.8, 14.2, Q34): a value outside the target range traps at run time
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    var g: f64 = 1.0e30 * (argc as f64);
    var k: i32 = g as i32;
    return k;
}
