// source: refs/zig/test/errors/concat_of_empty_slice_len_increment_beyond_bounds
// tags: portable zig needs-libc
// c-note: empty slice len incremented beyond bounds kept as bounds check: on overflow exit(0) mirroring Zig comptime error, otherwise return 1
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var len: usize = 0;
    len += 1;
    var bound: usize = 0;
    if (len > bound) {
        exit(0);
    }
    return 1;
}
