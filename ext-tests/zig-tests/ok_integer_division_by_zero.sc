// source: refs/zig/test/safety/integer_division_by_zero
// tags: portable zig needs-libc
// exit: 0
// c-note: div0(999,0) kept as divisor-zero check; exit(0) on zero mirroring custom panic
extern "C" { fn exit(status: c_int) -> void; }
fn div0(a: i32, b: i32) -> i32 {
    if (b == 0) { exit(0); }
    return a / b;
}
fn main() -> i32 {
    var x: i32 = div0(999, 0);
    return 1;
}
