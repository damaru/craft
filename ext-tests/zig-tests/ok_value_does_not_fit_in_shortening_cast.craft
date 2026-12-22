// source: refs/zig/test/safety/value_does_not_fit_in_shortening_cast
// tags: portable zig needs-libc
// c-note: i32 200 cast to i8 does not fit kept as range check; exit(0) on panic mirroring Zig panic handler
extern "C" {
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var x: i32 = 200;
    if (x > 127) { exit(0); }
    if (x < -128) { exit(0); }
    return 1;
}
