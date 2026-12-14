// source: refs/zig/test/behavior/bitpack-struct.zig
// tags: portable zig
// c-note: bitpack structs have no SafeC spelling; modelled as a plain backing c_uint with explicit shift/mask field access, keeping the value checks from the source
fn main() -> i32 {
    var backing_big: c_ulonglong = 305419896;
    var backing: c_uint = backing_big as c_uint;
    var one: c_uint = 1;
    var bool_a: bool = (backing & one) != 0;
    var bool_b: bool = ((backing >> 1) & one) != 0;
    var bool_c: bool = ((backing >> 2) & one) != 0;
    var bool_d: bool = ((backing >> 3) & one) != 0;
    if (bool_a) {
        return 1;
    }
    if (bool_b) {
        return 1;
    }
    if (bool_c) {
        return 1;
    }
    if (!bool_d) {
        return 1;
    }
    var f1023: c_uint = 1023;
    var u10a: c_uint = (backing >> 12) & f1023;
    var e841: c_uint = 841;
    if (u10a != e841) {
        return 1;
    }
    var small: c_ushort = 17298;
    var f255: c_ushort = 255;
    var val: c_ushort = small & f255;
    var e18: c_ushort = 18;
    if (val != e18) {
        return 1;
    }
    small = 4883;
    var e4883: c_ushort = 4883;
    if (small != e4883) {
        return 1;
    }
    var frame_num: c_uint = 32750;
    var fmask_big: c_ulonglong = 1048575;
    var fmask: c_uint = fmask_big as c_uint;
    var masked: c_uint = frame_num & fmask;
    var e32750: c_uint = 32750;
    if (masked != e32750) {
        return 1;
    }
    return 0;
}
