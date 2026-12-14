// source: refs/zig/test/behavior/saturating_arithmetic.zig
// tags: portable zig
// c-note: +| saturating add/sub/shl modelled with explicit range checks clamped to type bounds (i8/u8 lanes); generic/comptime_int/vector cases dropped, no SafeC spelling
fn sat_add_i8(lhs: i32, rhs: i32) -> i32 {
    var r: i32 = lhs + rhs;
    if (r > 127) {
        return 127;
    }
    if (r < -128) {
        return -128;
    }
    return r;
}

fn sat_sub_i8(lhs: i32, rhs: i32) -> i32 {
    var r: i32 = lhs - rhs;
    if (r > 127) {
        return 127;
    }
    if (r < -128) {
        return -128;
    }
    return r;
}

fn main() -> i32 {
    if (sat_add_i8(-3, 10) != 7) {
        return 1;
    }
    if (sat_add_i8(3, -10) != -7) {
        return 1;
    }
    if (sat_add_i8(-128, -128) != -128) {
        return 1;
    }
    if (sat_add_i8(127, 127) != 127) {
        return 1;
    }
    if (sat_sub_i8(-128, 1) != -128) {
        return 1;
    }
    if (sat_sub_i8(127, -1) != 127) {
        return 1;
    }
    var u: i32 = 255 + 255;
    if (u > 255) {
        u = 255;
    }
    if (u != 255) {
        return 1;
    }
    return 0;
}
