// source: refs/zig/test/safety/integer_addition_overflow
// tags: portable zig needs-libc
// exit: 0
// c-note: u16 65530+10 overflow panic kept as range check; exit(0) on overflow mirroring custom panic
extern "C" { fn exit(status: c_int) -> void; }
fn main() -> i32 {
    var a: i32 = 65530;
    var b: i32 = 10;
    if (a > 65535 - b) { exit(0); }
    return 1;
}
