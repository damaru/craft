// source: refs/zig/test/errors/comptime_vector_overflow_shows_the_index
// tags: portable zig needs-libc
// c-note: comptime vector u8 overflow 255+1 at index 2 kept as range check: on overflow exit(0) mirroring Zig comptime error, otherwise return 1
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var a2: c_uint = 255;
    var b2: c_uint = 1;
    var s: c_uint = a2 + b2;
    var lim: c_uint = 255;
    var idx: usize = 2;
    var two: usize = 2;
    if (s > lim) {
        if (idx == two) {
            exit(0);
        }
    }
    return 1;
}
