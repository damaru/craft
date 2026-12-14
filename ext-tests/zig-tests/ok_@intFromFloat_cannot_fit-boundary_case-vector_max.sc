// source: refs/zig/test/safety/@intFromFloat_cannot_fit-boundary_case-vector_max
// tags: portable zig needs-libc
// c-note: @intFromFloat panic on 512.0 (vector element) to i10 kept as range check (integer part of floating point value out of bounds); exit(0) on that panic, exit(1) otherwise, mirroring custom panic
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var x: f32 = 512.0;
    if (x > 511.0) {
        exit(0);
    }
    return 1;
}
