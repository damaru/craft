// source: refs/zig/test/safety/unwrap_error_switch
// tags: portable zig needs-libc
// c-note: catch switch on error Whatever reaching unreachable kept as status match; exit(0) on that panic path mirroring Zig panic handler
extern "C" {
    fn exit(status: c_int) -> void;
}
fn bar() -> i32 {
    return 1;
}
fn main() -> i32 {
    var e: i32 = bar();
    if (e == 1) { exit(0); }
    return 1;
}
