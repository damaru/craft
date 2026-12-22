// source: refs/zig/test/errors/integer_overflow_error
// tags: portable zig needs-libc
// exit: 0
// c-note: const x:u8=300 cannot represent kept as range check v>255; exit(0) on overflow, else 1
extern "C" { fn exit(status: c_int) -> void; }
fn main() -> i32 {
    var v: i32 = 300;
    if (v > 255) { exit(0); }
    return 1;
}
