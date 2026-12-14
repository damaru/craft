// source: refs/zig/test/errors/out_of_int_range_comptime_float_passed_to_intFromFloat
// tags: portable zig
// skip: @intFromFloat(200) to i8 is out of range, a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
