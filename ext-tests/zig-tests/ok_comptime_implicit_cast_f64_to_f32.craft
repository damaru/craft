// source: refs/zig/test/errors/comptime_implicit_cast_f64_to_f32
// tags: portable zig needs-libc
// c-note: implicit f64 16777217 to f32 kept as precision check: on lossy round-trip exit(0) mirroring Zig comptime error, otherwise return 1
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var x: f64 = 16777217.0;
    var y: f32 = x as f32;
    var back: f64 = y as f64;
    if (back != x) {
        exit(0);
    }
    return 1;
}
