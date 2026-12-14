// source: refs/zig/test/safety/pointer_slice_sentinel_mismatch
// tags: portable zig needs-libc
// c-note: ptr[0..3 :0] on {1,2,3,4} panics "sentinel mismatch: expected 0, found 4" -> exit(0); kept as an explicit check that buf[3] (the sentinel position) is 4 not 0, exit(0) on that panic, exit(1) otherwise, mirroring the custom panic (sentinel slices have no SafeC spelling)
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
