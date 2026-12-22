// source: refs/zig/test/safety/value_does_not_fit_in_shortening_cast-u0
// tags: portable zig needs-libc
// c-note: u8 1 cast to u0 does not fit kept as range check; exit(0) on panic mirroring Zig panic handler
extern "C" {
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var x: c_uchar = 1;
    if (x != 0) { exit(0); }
    return 1;
}
