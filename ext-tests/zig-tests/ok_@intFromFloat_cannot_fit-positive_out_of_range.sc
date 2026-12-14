// source: refs/zig/test/safety/@intFromFloat_cannot_fit-positive_out_of_range
// tags: portable zig needs-libc
// c-note: @intFromFloat panic on 256.2 to u8 in bar kept as range check (integer part of floating point value out of bounds); exit(0) on that panic, exit(1) otherwise, mirroring custom panic
extern "C" {
    fn exit(status: c_int) -> void;
}

fn bar(a: f32) -> c_uchar {
    if (a < 0.0) {
        exit(0);
    }
    if (a > 255.0) {
        exit(0);
    }
    return a as c_uchar;
}

fn main() -> c_uchar {
    var unused: c_uchar = bar(256.2);
    return 1;
}
