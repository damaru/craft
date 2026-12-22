// source: refs/zig/test/safety/@alignCast_misaligned
// tags: portable zig needs-libc
// c-note: @alignCast misalignment panic kept as alignment check in foo; exit(0) on incorrect alignment, exit(1) otherwise, mirroring custom panic
extern "C" {
    fn exit(status: c_int) -> void;
}

fn foo(p: ptr u8) -> u32 {
    var q: ptr u8 = p + 1;
    if ((q as usize) % 4 != 0) {
        exit(0);
    }
    var r: ptr u32 = q as ptr u32;
    return *r;
}

fn main() -> i32 {
    var array: [2]u32 = [0x11111111, 0x11111111];
    var bytes: ptr u8 = raw_ptr(array) as ptr u8;
    if (foo(bytes) != 0x11111111) {
        return 1;
    }
    return 1;
}
