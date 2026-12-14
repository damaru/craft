// source: refs/zig/test/safety/unsigned_shift_left_overflow
// tags: portable zig needs-libc
// c-note: @shlExact overflow on u16 0b0010111111111111 << 3 kept as bit-loss check; exit(0) on panic mirroring Zig panic handler
extern "C" {
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var a: c_ushort = 3063;
    var shifted: c_uint = (a as c_uint) << 3;
    var lim: c_uint = 65535;
    if ((shifted > lim)) { exit(0); }
    return 1;
}
