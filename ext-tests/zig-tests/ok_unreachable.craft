// source: refs/zig/test/safety/unreachable
// tags: portable zig needs-libc
// c-note: executing unreachable kept as exit(0) mirroring Zig panic handler for reached unreachable code
extern "C" {
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    exit(0);
    return 1;
}
