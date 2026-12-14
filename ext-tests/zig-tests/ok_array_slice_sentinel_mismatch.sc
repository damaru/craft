// source: refs/zig/test/safety/array_slice_sentinel_mismatch
// tags: portable zig needs-libc
// exit: 0
// c-note: sentinel mismatch panic (expected 0, found 4 at buf[3]) kept as explicit check; sentinel slices have no SafeC spelling so value at index 3 is compared directly; exit(0) on that panic, exit(1) otherwise
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var buf: [4]c_uchar = [1, 2, 3, 4];
    var zero_u: c_uchar = 0;
    if (buf[3] != zero_u) {
        exit(0);
    }
    exit(1);
    return 1;
}
