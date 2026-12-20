use a = include("a.sc");
use b = include("b.sc");
fn main() -> i32 {
    const x: u32 = a.clamped(5, 10);
    const y: u32 = b.plain(x);
    return y as i32 - 6;
}
