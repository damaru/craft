// source: refs/zig/test/safety/unsigned_shift_right_overflow
// tags: portable zig needs-libc
// c-note: @shrExact overflow on u16 0b0010111111111111 >> 3 kept as dropped-bits check; exit(0) on panic mirroring Zig panic handler
extern "C" {
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var a: c_ushort = 3063;
    var mask: c_ushort = 7;
    if (((a & mask)) != 0) { exit(0); }
    return 1;
}
