// source: refs/zig/test/safety/array_slice_sentinel_mismatch_vector
// tags: portable zig needs-libc
// exit: 0
// c-note: sentinel mismatch panic on vector elements ({0,0} vs {4,4} at buf[3]) kept as explicit check on both lanes; vectors have no SafeC spelling so lanes modelled as scalars; exit(0) on that panic
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var buf3a: c_uint = 4;
    var buf3b: c_uint = 4;
    var zero_u: c_uint = 0;
    if (buf3a != zero_u) {
        exit(0);
    }
    if (buf3b != zero_u) {
        exit(0);
    }
    exit(1);
    return 1;
}
