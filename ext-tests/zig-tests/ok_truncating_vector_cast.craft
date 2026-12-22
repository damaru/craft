// source: refs/zig/test/safety/truncating_vector_cast
// tags: portable zig needs-libc
// c-note: @intCast on vector element 0xdeadbeef to u16 traps (integer does not fit) kept as range check; exit(0) on that panic, exit(1) otherwise, mirroring custom panic
extern "C" {
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var x: c_ulonglong = 3735928559;
    if (x > 65535) {
        exit(0);
    }
    return 1;
}
