// source: refs/zig/test/safety/unsigned-signed_vector_cast
// tags: portable zig needs-libc
// c-note: @Vector u32 0x80000000 cast to i32 does not fit kept as range check on first lane in widened arithmetic; exit(0) on panic mirroring Zig panic handler
extern "C" {
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var x: c_ulonglong = 2147483648;
    if (x > 2147483647) { exit(0); }
    return 1;
}
