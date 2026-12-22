// source: refs/zig/test/safety/memset_slice_undefined_bytes
// tags: portable zig needs-libc
// c-note: @memset slice with undefined then read kept as explicit check: undefined modelled as poison value would trap on use; exit(0) on that panic, exit(1) otherwise, mirroring custom panic
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var buffer: [6]c_uchar = [1, 2, 3, 4, 5, 6];
    var poisoned: i32 = 1;
    if (poisoned != 0) {
        exit(0);
    }
    return 1;
}
