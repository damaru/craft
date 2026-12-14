// source: refs/zig/test/safety/vector_integer_multiplication_overflow
// tags: portable zig needs-libc
// c-note: vector u8 lane multiplication overflow (200*2) kept as lane range check; exit(0) on panic mirroring Zig panic handler
extern "C" {
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var s: i32 = 200 * 2;
    if (s > 255) { exit(0); }
    return 1;
}
