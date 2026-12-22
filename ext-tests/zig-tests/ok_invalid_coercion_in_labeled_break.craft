// source: refs/zig/test/errors/invalid_coercion_in_labeled_break
// tags: portable zig needs-libc
// exit: 0
// c-note: break :label 256 to u8 result cannot represent kept as v>255 check; exit(0) on overflow
extern "C" { fn exit(status: c_int) -> void; }
fn main() -> i32 {
    var v: i32 = 256;
    if (v > 255) { exit(0); }
    return 1;
}
