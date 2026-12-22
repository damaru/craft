// source: refs/zig/test/errors/division_by_zero
// tags: portable zig needs-libc
// c-note: comptime integer and float division by zero kept as divisor-zero checks: on zero exit(0) mirroring Zig comptime error, otherwise return 1
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var xu: c_uint = 1;
    var zu: c_uint = 0;
    if (zu == 0) {
        exit(0);
    }
    var y: c_uint = xu / zu;
    if (y == zu) {
        return 1;
    }
    return 1;
}
