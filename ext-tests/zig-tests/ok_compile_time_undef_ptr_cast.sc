// source: refs/zig/test/errors/compile_time_undef_ptr_cast
// tags: portable zig needs-libc
// c-note: @ptrCast of undefined pointer kept as undef-flag check (undefined modelled as 1): on undef exit(0) mirroring Zig comptime error, otherwise return 1
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var undef_flag: i32 = 1;
    var zero: i32 = 0;
    if (undef_flag != zero) {
        exit(0);
    }
    var undef_ptr: ptr i32 = null;
    if (undef_ptr == null) {
        return 1;
    }
    return 1;
}
