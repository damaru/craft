// source: refs/zig/test/errors/compile_time_null_ptr_cast
// tags: portable zig needs-libc
// c-note: @ptrCast of null optional kept as null check: on null exit(0) mirroring Zig comptime error, otherwise return 1
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var opt_ptr: ptr i32 = null;
    if (opt_ptr == null) {
        exit(0);
    }
    var p: ptr i32 = opt_ptr;
    if (p == null) {
        return 1;
    }
    return 1;
}
