// source: refs/zig/test/safety/slice_cast_change_len_0
// tags: portable zig needs-libc
// c-note: slice length 3 does not divide into [2]u8 elements panic kept as length check; exit(0) on panic, exit(1) otherwise
extern "C" {
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var len: i32 = 3;
    if ((len % 2) != 0) { exit(0); }
    return 1;
}
