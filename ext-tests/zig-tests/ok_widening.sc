// source: refs/zig/test/behavior/widening.zig
// tags: portable zig
// c-note: integer/float widening kept with explicit as conversions; u0/f16/f80/f128 limbs dropped as they have no SafeC spelling
fn main() -> i32 {
    var a: c_uchar = 250;
    var b: c_ushort = a as c_ushort;
    var c: c_uint = b as c_uint;
    var d: c_ulonglong = c as c_ulonglong;
    if (d as c_uchar != a) { return 1; }
    var x: i32 = 200;
    var s: c_longlong = x as c_longlong;
    if (s != 200) { return 1; }
    var f1: f32 = 12.34;
    var f2: f64 = f1 as f64;
    if (f2 != 12.34) { return 1; }
    return 0;
}
