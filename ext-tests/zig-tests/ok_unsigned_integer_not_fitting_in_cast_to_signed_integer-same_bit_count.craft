// source: refs/zig/test/safety/unsigned_integer_not_fitting_in_cast_to_signed_integer-same_bit_count
// tags: portable zig needs-libc
// c-note: u8 245 cast to i8 does not fit kept as range check; exit(0) on panic mirroring Zig panic handler
extern "C" {
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var value: c_uchar = 245;
    var lim: c_schar = 127;
    if (value as i32 > lim as i32) { exit(0); }
    return 1;
}
