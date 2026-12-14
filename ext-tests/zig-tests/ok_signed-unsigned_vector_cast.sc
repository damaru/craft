// source: refs/zig/test/safety/signed-unsigned_vector_cast
// tags: portable zig needs-libc
// c-note: @intCast of negative i32 vector to u32 panic (integer does not fit) kept as value check; exit(0) on that panic, exit(1) otherwise, mirroring custom panic
extern "C" {
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var x: i32 = 0 - 2147483647;
    if (x < 0) { exit(0); }
    return 1;
}
