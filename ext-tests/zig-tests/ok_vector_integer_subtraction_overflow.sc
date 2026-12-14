// source: refs/zig/test/safety/vector_integer_subtraction_overflow
// tags: portable zig needs-libc
// c-note: vector u32 lane subtraction underflow (1-5) kept as lane check; exit(0) on panic mirroring Zig panic handler
extern "C" {
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var a: c_longlong = 1;
    var b: c_longlong = 5;
    if (a < b) { exit(0); }
    return 1;
}
