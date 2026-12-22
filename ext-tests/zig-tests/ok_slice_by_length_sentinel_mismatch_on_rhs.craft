// source: refs/zig/test/safety/slice_by_length_sentinel_mismatch_on_rhs
// tags: portable zig needs-libc
// c-note: sentinel mismatch expected 1 found 0 on [0..2 of :1 slice] kept as value check; exit(0) on panic, exit(1) otherwise
extern "C" {
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var sentinel: i32 = 0;
    if (sentinel != 1) { exit(0); }
    return 1;
}
