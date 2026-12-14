// source: refs/zig/test/behavior/wrapping_arithmetic.zig
// tags: portable zig
// c-note: wrapping operators map to SafeC wrapping arithmetic via i32 widening and explicit as casts; narrow i2/u2/u3/i128/u128 limbs dropped, i8/u8/i64 limbs kept
fn main() -> i32 {
    var a: i32 = -128 + -128;
    var x: c_schar = a as c_schar;
    if ((x as i32) != 0) { return 1; }
    var b: i32 = 255 + 255;
    var y: c_uchar = (b & 255) as c_uchar;
    if ((y as i32) != 254) { return 1; }
    var c: i32 = 127 + 127;
    var z: c_schar = (c - 256) as c_schar;
    if ((z as i32) != -2) { return 1; }
    var w: c_longlong = 9223372036854775807;
    w = w + 1;
    var mn: c_longlong = 0 - 9223372036854775807 - 1;
    if (w != mn) { return 1; }
    return 0;
}
