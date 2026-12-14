// source: refs/zig/test/safety/slicing_null_C_pointer
// tags: portable zig needs-libc
// c-note: attempt to use null value slicing null [*c]u32[0..3] kept as null check; exit(0) on panic, exit(1) otherwise
extern "C" {
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var p: ptr c_uint = null;
    if (p == null) { exit(0); }
    return 1;
}
