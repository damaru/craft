// source: refs/zig/test/errors/non_float_passed_to_intFromFloat
// tags: portable zig needs-libc
// c-note: @intFromFloat(i32) is a Zig compile-time error; modelled as a real f64-to-i32 conversion of 54.0 -> 54 (float literals kept in vars)
fn main() -> i32 {
    var f: f64 = 54.0;
    var x: i32 = f as i32;
    if (x != 54) {
        return 1;
    }
    return 0;
}
