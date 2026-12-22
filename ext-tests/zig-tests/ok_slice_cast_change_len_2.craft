// source: refs/zig/test/safety/slice_cast_change_len_2
// tags: portable zig needs-libc
// c-note: slice length 1 of [3]u8 does not divide into [2]u8 elements panic kept as size check; exit(0) on panic, exit(1) otherwise
extern "C" {
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var len: i32 = 1;
    if ((len * 3) % 2 != 0) { exit(0); }
    return 1;
}
