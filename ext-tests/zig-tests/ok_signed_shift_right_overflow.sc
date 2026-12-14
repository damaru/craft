// source: refs/zig/test/safety/signed_shift_right_overflow
// tags: portable zig needs-libc
// c-note: @shrExact(-16385, 1) on i16 overflow panic kept as value check; exit(0) on that panic, exit(1) otherwise, mirroring custom panic
extern "C" {
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var a: i32 = 0 - 16385;
    if (a < 0 - 16384) { exit(0); }
    return 1;
}
