// source: refs/zig/test/errors/comptime_slice_of_undefined_pointer_non-zero_len
// tags: portable zig needs-libc
// c-note: non-zero slice of undefined pointer kept as undef-flag check: on undef with len 1 exit(0) mirroring Zig comptime error, otherwise return 1
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var undef_flag: i32 = 1;
    var zero: i32 = 0;
    var len: usize = 1;
    var one: usize = 1;
    if (undef_flag != zero) {
        if (len == one) {
            exit(0);
        }
    }
    return 1;
}
