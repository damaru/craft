// source: refs/zig/test/errors/comptime_slice-sentinel_does_not_match_memory_at_target_index_unterminated
// tags: portable zig needs-libc
// c-note: slice sentinel 0 not matching memory byte 100 at index 3 kept as byte check: on mismatch exit(0) mirroring Zig comptime error, otherwise return 1
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var target: [14]c_uchar = [97, 98, 99, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0];
    var at3: c_uchar = target[3];
    var d: c_uchar = 100;
    var zero: c_uchar = 0;
    if (at3 == d) {
        if (at3 != zero) {
            exit(0);
        }
    }
    return 1;
}
