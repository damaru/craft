// source: refs/zig/test/safety/vector_integer_addition_overflow
// tags: portable zig needs-libc
// c-note: vector lane addition overflow (2147483643+7) kept as lane range check; exit(0) on panic mirroring Zig panic handler
extern "C" {
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var s: c_longlong = 2147483643;
    s = s + 7;
    if (s > 2147483647) { exit(0); }
    return 1;
}
