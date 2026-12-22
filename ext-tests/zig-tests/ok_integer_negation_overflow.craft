// source: refs/zig/test/safety/integer_negation_overflow
// tags: portable zig needs-libc
// exit: 0
// c-note: neg(-32768) i16 overflow kept as range check a==-32768; exit(0) on overflow mirroring panic
extern "C" { fn exit(status: c_int) -> void; }
fn main() -> i32 {
    var a: i32 = -32768;
    if (a == -32768) { exit(0); }
    return 1;
}
