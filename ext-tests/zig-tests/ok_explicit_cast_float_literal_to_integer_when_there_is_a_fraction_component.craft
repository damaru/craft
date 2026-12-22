// source: refs/zig/test/errors/explicit_cast_float_literal_to_integer_when_there_is_a_fraction_component
// tags: portable zig
// c-note: @as(i32, 12.34) fractional coercion kept as fraction check on the float value
fn entry() -> i32 {
    var f: f64 = 12.34;
    var t: i32 = f as i32;
    if (f != (t as f64)) {
        return 1;
    }
    return t;
}
