// source: refs/zig/test/errors/add_sat_on_undefined_value
// tags: portable zig
// c-note: @compileLog of saturating add on undefined modelled as runtime values: undefined is 0, saturating add clamped to i64 range, logged values checked (32, 33 limbs kept)
fn add_sat_i64(a: i64, b: i64) -> i64 {
    var s: i64 = a + b;
    if (b > 0) {
        if (s < a) {
            s = 9223372036854775807;
        }
    }
    if (b < 0) {
        if (s > a) {
            s = -9223372036854775807 - 1;
        }
    }
    return s;
}

fn main() -> i32 {
    var undef: i64 = 0;
    var not_undef: i64 = 32;
    if (add_sat_i64(undef, 0) != 0) {
        return 1;
    }
    if (add_sat_i64(not_undef, 0) != 32) {
        return 1;
    }
    if (add_sat_i64(0, not_undef) != 32) {
        return 1;
    }
    if (add_sat_i64(not_undef, 1) != 33) {
        return 1;
    }
    if (add_sat_i64(1, not_undef) != 33) {
        return 1;
    }
    return 0;
}
