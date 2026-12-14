// source: refs/zig/test/errors/disallow_coercion_from_non-null-terminated_pointer_to_null-terminated_pointer
// tags: portable zig needs-libc
// c-note: coercion from non-null-terminated pointer to sentinel pointer kept as sentinel-byte check: on missing terminator exit(0) mirroring Zig comptime error, otherwise return 1
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var no_zero: [5]c_uchar = [104, 101, 108, 108, 111];
    var last: c_uchar = no_zero[4];
    var zero: c_uchar = 0;
    if (last != zero) {
        exit(0);
    }
    return 1;
}
