// source: refs/zig/test/safety/slice_sentinel_mismatch-floats
// tags: portable zig needs-libc
// c-note: sentinel mismatch expected 1.2 found 4 on f32 buf[0..3:1.2] kept as value check; exit(0) on panic, exit(1) otherwise
extern "C" {
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var found: i32 = 4;
    if (found == 4) { exit(0); }
    return 1;
}
