// source: refs/zig/test/errors/concat_vector_overflow
// tags: portable zig needs-libc
// c-note: vector concat length 4294967296 too big kept as range check: on overflow exit(0) mirroring Zig comptime error, otherwise return 1
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var la: c_ulonglong = 2147483646;
    var lb: c_ulonglong = 2147483650;
    var tot: c_ulonglong = la + lb;
    var lim: c_ulonglong = 4294967295;
    if (tot > lim) {
        exit(0);
    }
    return 1;
}
