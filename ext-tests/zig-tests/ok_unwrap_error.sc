// source: refs/zig/test/safety/unwrap_error
// tags: portable zig needs-libc
// c-note: bar() catch unreachable on error Whatever kept as status check; exit(0) on that panic path mirroring Zig panic handler
extern "C" {
    fn exit(status: c_int) -> void;
}
fn bar() -> i32 {
    return 1;
}
fn main() -> i32 {
    var e: i32 = bar();
    if (e != 0) { exit(0); }
    return 1;
}
