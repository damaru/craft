// source: refs/zig/test/safety/integer_multiplication_overflow
// tags: portable zig needs-libc
// exit: 0
// c-note: u16 300*6000 overflow kept as range check against 65535; exit(0) on overflow mirroring panic
extern "C" { fn exit(status: c_int) -> void; }
fn main() -> i32 {
    var a: i32 = 300;
    var b: i32 = 6000;
    var lim: i32 = 65535;
    if (a > lim / b) { exit(0); }
    return 1;
}
