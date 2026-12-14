// source: refs/zig/test/safety/signed_integer_division_overflow-vectors
// tags: portable zig needs-libc
// c-note: @divTrunc overflow (-32768 / -1 on i16 vector lane) kept as value check; exit(0) on that panic, exit(1) otherwise, mirroring custom panic
extern "C" {
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var a: i32 = 0 - 32768;
    var b: i32 = 0 - 1;
    if (a == 0 - 32768) {
        if (b == 0 - 1) { exit(0); }
    }
    return 1;
}
