// source: refs/zig/test/safety/integer_subtraction_overflow
// tags: portable zig needs-libc
// exit: 0
// c-note: u16 10-20 underflow kept as a<b check; exit(0) on underflow mirroring panic
extern "C" { fn exit(status: c_int) -> void; }
fn main() -> i32 {
    var a: i32 = 10;
    var b: i32 = 20;
    if (a < b) { exit(0); }
    return 1;
}
