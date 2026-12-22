// source: refs/zig/test/errors/comptime_slice-sentinel_is_out_of_bounds_terminated
// tags: portable zig needs-libc
// c-note: slice end 15 exceeding terminated array length 14 kept as bounds check: on overflow exit(0) mirroring Zig comptime error, otherwise return 1
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var end: usize = 15;
    var len: usize = 14;
    if (end > len) {
        exit(0);
    }
    return 1;
}
