// source: refs/zig/test/safety/@intFromFloat_cannot_fit-negative_out_of_range
// tags: portable zig needs-libc
// c-note: @intFromFloat panic on -129.1 to i8 in bar kept as range check (integer part of floating point value out of bounds); exit(0) on that panic, exit(1) otherwise, mirroring custom panic
extern "C" {
    fn exit(status: c_int) -> void;
}

fn bar(a: f32) -> i32 {
    if (a < -128.0) {
        exit(0);
    }
    if (a > 127.0) {
        exit(0);
    }
    return a as i32;
}

fn main() -> i32 {
    var unused: i32 = bar(-129.1);
    return 1;
}
