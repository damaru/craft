// source: refs/zig/test/safety/signed_integer_not_fitting_in_cast_to_unsigned_integer-widening
// tags: portable zig needs-libc
// c-note: @intCast(c_short -1 to u32) panic kept as value check; exit(0) on that panic, exit(1) otherwise, mirroring custom panic
extern "C" {
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var v: c_short = 0 - 1;
    if (v < 0) { exit(0); }
    return 1;
}
