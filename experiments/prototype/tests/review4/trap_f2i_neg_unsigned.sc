// trap: float to integer conversion out of range or NaN
// R4-03 (spec 4.8): a negative value below zero does not convert to an unsigned type
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    var g: f64 = 0.0 - (argc as f64);
    var k: u32 = g as u32;
    return k as i32;
}
