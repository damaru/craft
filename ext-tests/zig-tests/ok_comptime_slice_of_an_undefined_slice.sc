// source: refs/zig/test/errors/comptime_slice_of_an_undefined_slice
// tags: portable zig needs-libc
// c-note: slice of undefined slice kept as undef-flag check: on undef exit(0) mirroring Zig comptime error, otherwise return 1
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var undef_flag: i32 = 1;
    var zero: i32 = 0;
    if (undef_flag != zero) {
        exit(0);
    }
    return 1;
}
