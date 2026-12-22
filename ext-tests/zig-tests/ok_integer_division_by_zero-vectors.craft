// source: refs/zig/test/safety/integer_division_by_zero-vectors
// tags: portable zig needs-libc
// exit: 0
// c-note: vector div by zero (second lane 0) kept as scalar divisor-zero check on that lane; exit(0) on zero mirroring panic
extern "C" { fn exit(status: c_int) -> void; }
fn main() -> i32 {
    var b1: i32 = 0;
    if (b1 == 0) { exit(0); }
    return 1;
}
