// trap: float to integer conversion out of range or NaN
// R4-03 (spec 4.8, Q34): NaN traps
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    var inf: f64 = (argc as f64) * 1.0e308 * 10.0;
    var nan: f64 = inf - inf;
    var k: i32 = nan as i32;
    return k;
}
