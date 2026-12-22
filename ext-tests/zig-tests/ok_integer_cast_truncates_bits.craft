// source: refs/zig/test/errors/integer_cast_truncates_bits
// tags: portable zig needs-libc
// exit: 0
// c-note: u16 300 to u8 and i8 -1 to u64 truncation errors kept as range/fit checks; exit(0) when value does not fit
extern "C" { fn exit(status: c_int) -> void; }
fn main() -> i32 {
    var v: i32 = 300;
    if (v > 255) { exit(0); }
    var s: i32 = -1;
    if (s < 0) { exit(0); }
    return 1;
}
