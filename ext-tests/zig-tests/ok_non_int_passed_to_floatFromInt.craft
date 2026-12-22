// source: refs/zig/test/errors/non_int_passed_to_floatFromInt
// tags: portable zig needs-libc
// c-note: @floatFromInt(1.1) is a Zig compile-time error; modelled as a real i32-to-f32 conversion of 1 -> 1.0
fn main() -> i32 {
    var n: i32 = 1;
    var x: f32 = n as f32;
    var one: f32 = 1.0;
    if (x != one) {
        return 1;
    }
    return 0;
}
