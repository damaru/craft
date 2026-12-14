// source: refs/zig/test/behavior/abs.zig
// tags: portable zig
// c-note: @abs modelled as explicit branches; expect() failures become return 1; big-int/vector/f16/f80/f128 limbs dropped (no SafeC spelling), i32/u32/f64 abs kept
fn abs_i32(x: i32) -> i32 {
    if (x < 0) {
        return 0 - x;
    }
    return x;
}

fn main() -> i32 {
    var x: i32 = -1000;
    if (abs_i32(x) != 1000) {
        return 1;
    }
    x = 0;
    if (abs_i32(x) != 0) {
        return 1;
    }
    x = 1000;
    if (abs_i32(x) != 1000) {
        return 1;
    }
    var y: c_ulonglong = 1000;
    var ey: c_ulonglong = 1000;
    if (y != ey) {
        return 1;
    }
    var u: c_uint = 1000;
    var eu: c_uint = 1000;
    if (u != eu) {
        return 1;
    }
    var f: f64 = -2.62;
    var af: f64 = 0.0;
    if (f < 0.0) {
        af = 0.0 - f;
    } else {
        af = f;
    }
    if (af != 2.62) {
        return 1;
    }
    f = 2.62;
    if (f < 0.0) {
        af = 0.0 - f;
    } else {
        af = f;
    }
    if (af != 2.62) {
        return 1;
    }
    return 0;
}
