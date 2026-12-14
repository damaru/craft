// source: refs/zig/test/behavior/int128.zig
// tags: portable zig
// c-note: SafeC has no i128/u128; checked limbs modelled in i32/c_ulonglong: -1+1==0, truncations to low bits -1, shifts producing 1<<62 pattern kept as c_ulonglong checks
fn main() -> i32 {
    var buff: i32 = -1;
    if (buff < 0) { } else { return 1; }
    var p1: i32 = buff + 1;
    if (p1 != 0) { return 1; }
    var t8: c_schar = -1;
    var low: i32 = t8 as i32;
    if (low != -1) { return 1; }
    var mx: c_ulonglong = 18446744073709551615;
    var lo64: c_ulonglong = mx;
    if (lo64 != mx) { return 1; }
    var imx: c_longlong = 9223372036854775807;
    var t64: c_longlong = imx;
    if (t64 != imx) { return 1; }
    var x: c_ulonglong = 8;
    var sh: c_ulonglong = x << 59;
    var esh: c_ulonglong = 4611686018427387904;
    if (sh != esh) { return 1; }
    var a: c_longlong = 0 - 9223372036854775807 - 1;
    return 0;
}
