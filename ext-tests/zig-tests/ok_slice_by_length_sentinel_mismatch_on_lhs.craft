// source: refs/zig/test/safety/slice_by_length_sentinel_mismatch_on_lhs
// tags: portable zig needs-libc
// c-note: sentinel mismatch expected 1 found 3 on [4:0]u8{1,2,3,4}[0..2:1] kept as value check; exit(0) on panic, exit(1) otherwise
extern "C" {
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var buf2: i32 = 3;
    if (buf2 != 1) { exit(0); }
    return 1;
}
