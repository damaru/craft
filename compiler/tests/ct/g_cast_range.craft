// dump: consts
// `as` truncates rather than trapping, in compile-time code as at run time:
// the value is taken modulo the target width.  Deviation from d42's
// `err_cast_range`: an out-of-range explicit cast is not a diagnostic in
// this implementation, so the fixture records the wrap it does produce.
const X: u8 = 300 as u8;
const Y: i8 = 200 as i8;
const Z: u8 = (-1) as u8;
fn main() -> i32 { return 0; }
