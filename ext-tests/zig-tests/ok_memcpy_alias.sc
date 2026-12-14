// source: refs/zig/test/safety/memcpy_alias
// tags: portable zig needs-libc
// c-note: @memcpy arguments alias panic on overlapping ranges [0..5) and [4..9) kept as explicit overlap check; exit(0) on that panic, exit(1) otherwise, mirroring custom panic
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var buffer: [10]c_uchar = [1, 2, 1, 2, 1, 2, 1, 2, 1, 2];
    var len: usize = 5;
    var d0: usize = 0;
    var d1: usize = len;
    var s0: usize = 4;
    var s1: usize = 4 + len;
    if (d0 < s1 && s0 < d1) {
        exit(0);
    }
    return 1;
}
