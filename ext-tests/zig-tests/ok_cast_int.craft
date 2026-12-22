// source: refs/zig/test/behavior/cast_int.zig
// tags: portable zig
// c-note: @intCast/@truncate checks modelled with explicit range/mask casts; exotic widths modelled on c_ulonglong/c_uint values, keeping the shift and truncation value checks from the source
fn main() -> i32 {
    var y: i32 = 120;
    var allones: c_ulonglong = 0xffffffffffffffff;
    var z: c_ulonglong = allones >> (y as c_ulonglong);
    var e255: c_ulonglong = 255;
    if (z != e255) { return 1; }
    var x: c_schar = -5;
    var x2: i32 = x as i32;
    if (x2 != -5) { return 1; }
    var v: c_ulonglong = 6417;
    var a: c_ulonglong = v;
    var b: c_ulonglong = v;
    var c: c_ulonglong = a;
    if (a != v) { return 1; }
    var e6417: c_ulonglong = 6417;
    if (b != e6417) { return 1; }
    if (c != e6417) { return 1; }
    var w: c_ulonglong = 0x1234567812345678;
    var mask: c_ulonglong = 2097151;
    var d: c_ulonglong = w & mask;
    var ed: c_ulonglong = 1339544;
    if (d != ed) { return 1; }
    return 0;
}
