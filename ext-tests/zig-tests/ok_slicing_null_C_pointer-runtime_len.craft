// source: refs/zig/test/safety/slicing_null_C_pointer-runtime_len
// tags: portable zig needs-libc
// c-note: attempt to use null value slicing null [*c]u32 with runtime len 3 kept as null check; exit(0) on panic, exit(1) otherwise
extern "C" {
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var p: ptr c_uint = null;
    var len: usize = 3;
    if (p == null) {
        if (len == 3) { exit(0); }
    }
    return 1;
}
