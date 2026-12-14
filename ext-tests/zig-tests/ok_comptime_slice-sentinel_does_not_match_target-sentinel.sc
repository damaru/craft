// source: refs/zig/test/errors/comptime_slice-sentinel_does_not_match_target-sentinel
// tags: portable zig needs-libc
// c-note: slice sentinel 255 not matching memory byte 0 at index 14 kept as byte check: on mismatch exit(0) mirroring Zig comptime error, otherwise return 1
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var target: [15]c_uchar = [97, 98, 99, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0];
    var at14: c_uchar = target[14];
    var zero: c_uchar = 0;
    var sent: c_uchar = 255;
    if (at14 == zero) {
        if (at14 != sent) {
            exit(0);
        }
    }
    return 1;
}
