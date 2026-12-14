// source: refs/zig/test/behavior/bitcast.zig
// tags: portable zig
// c-note: @bitCast between same-width ints modelled as as-casts (SafeC wraps); exotic widths, vectors, f80/f128 and nested-array limbs dropped, expect() failures become return 1
fn main() -> i32 {
    var s: i32 = -1;
    var u: c_uint = s as c_uint;
    var mx: c_ulonglong = 4294967295;
    var mxu: c_uint = mx as c_uint;
    if (u != mxu) {
        return 1;
    }
    var s2: i32 = u as i32;
    if (s2 != -1) {
        return 1;
    }
    var mxi: i32 = 2147483647;
    var umx: c_uint = mxi as c_uint;
    var eu_big: c_ulonglong = 2147483647;
    var eu: c_uint = eu_big as c_uint;
    if (umx != eu) {
        return 1;
    }
    var hi: c_ulonglong = 2147483648;
    var signbit: c_uint = hi as c_uint;
    var s3: i32 = signbit as i32;
    if (s3 != -2147483647 - 1) {
        return 1;
    }
    var zero: c_uint = 0;
    if ((zero as i32) != 0) {
        return 1;
    }
    var b: c_uchar = 255;
    var sb: c_schar = b as c_schar;
    var ebs: c_schar = -1;
    if (sb != ebs) {
        return 1;
    }
    return 0;
}
