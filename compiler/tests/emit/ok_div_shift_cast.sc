// q: Q83
// Checked division, remainder, shift and `as` conversions in their
// non-trapping range.
// run: 2 1 32 64 44 255 3 65
use io = cinclude("stdio.h");

fn main() -> i32 {
    var x: i32 = 7;
    var y: i32 = 3;
    var q: i32 = x / y;
    var r: i32 = x % y;
    var n: i32 = 5;
    var l: i32 = 1 << n;
    var s: i32 = 256 >> 2;
    var c: u8 = 300 as u8;
    var d: i32 = (-1 as u8) as i32;
    var f: f64 = 3.9;
    var g: i32 = f as i32;
    var h: char = 65 as char;
    var k: i32 = h as i32;
    io.printf("%d %d %d %d %u %d %d %d\n", q, r, l, s, c as u32, d, g, k);
    return 0;
}
