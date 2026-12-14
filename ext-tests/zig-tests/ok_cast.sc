// source: refs/zig/test/behavior/cast.zig
// tags: portable zig
// c-note: integer casts kept as typed value checks; @intCast/@floatFromInt/@truncate narrowing modelled with range/mask checks and `as` casts of variables; optional peer-type, comptime and vector casts dropped
fn main() -> i32 {
    var x: usize = 13;
    var ex: usize = 13;
    if (x != ex) { return 1; }
    var vga: i32 = 753664;
    if (vga != 753664) { return 1; }
    var b: bool = true;
    var zero_u: usize = 0;
    var three_u: usize = 3;
    var v: usize = if (b) { zero_u } else { three_u };
    if (v != zero_u) { return 1; }
    var a: c_ulonglong = 255;
    var c: c_uchar = a as c_uchar;
    var e255: c_uchar = 255;
    if (c != e255) { return 1; }
    var f: f32 = 1234.0;
    if (f != 1234.0) { return 1; }
    var i: i32 = 1234;
    var g: f64 = i as f64;
    if (g != 1234.0) { return 1; }
    var big: c_ulonglong = 268436002;
    var mask: c_ulonglong = 65535;
    var t: c_ushort = (big & mask) as c_ushort;
    var e546: c_ushort = 546;
    if (t != e546) { return 1; }
    return 0;
}
