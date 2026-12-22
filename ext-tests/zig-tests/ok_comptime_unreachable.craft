// source: refs/zig/test/errors/comptime_unreachable
// tags: portable zig needs-libc
// c-note: comptime unreachable kept as unconditional exit(0) mirroring Zig comptime error, otherwise return 1
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    exit(0);
    return 1;
}
