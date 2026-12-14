// source: refs/zig/test/errors/intFromFloat_comptime_safety
// tags: portable zig needs-libc
// exit: 0
// c-note: comptime @intFromFloat out-of-range (-129.1 to i8, -1.1/256.1 to u8) kept as range checks mirroring Zig error; exit(0) when value cannot fit
extern "C" { fn exit(status: c_int) -> void; }
fn main() -> i32 {
    var f1: f32 = -129.1;
    if (f1 < -128.0) { exit(0); }
    var f2: f32 = -1.1;
    if (f2 < 0.0) { exit(0); }
    var f3: f32 = 256.1;
    if (f3 > 255.0) { exit(0); }
    return 1;
}
