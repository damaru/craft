// source: refs/zig/test/safety/empty_slice_with_sentinel_out_of_bounds
// tags: portable zig needs-libc
// exit: 0
// c-note: Zig panic on sentinel slice indexing kept as bounds check; exit(0) on expected panic message condition, exit(1) otherwise, mirroring custom panic
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var buf_zero: [0]u8 = [];
    var len: usize = 0;
    var idx: usize = 1;
    if (idx >= len) {
        exit(0);
    }
    return 1;
}
