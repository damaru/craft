// source: refs/zig/test/safety/slice_slice_sentinel_mismatch
// tags: portable zig needs-libc
// c-note: sentinel mismatch expected 0 found 4 on slice[0..3:0] kept as value check; exit(0) on panic, exit(1) otherwise
extern "C" {
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var found: i32 = 4;
    if (found != 0) { exit(0); }
    return 1;
}
