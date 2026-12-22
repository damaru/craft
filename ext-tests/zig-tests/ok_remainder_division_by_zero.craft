// source: refs/zig/test/safety/remainder_division_by_zero
// tags: portable zig needs-libc
// exit: 0
// c-note: division-by-zero panic in @rem kept as explicit zero-divisor check; exit(0) on that panic, exit(1) otherwise, mirroring custom panic
extern "C" {
    fn exit(status: c_int) -> void;
}

fn rem0(a: i32, b: i32) -> i32 {
    if (b == 0) {
        exit(0);
    }
    return a % b;
}

fn main() -> i32 {
    var x: i32 = rem0(999, 0);
    if (x == 12345) {
        return 2;
    }
    exit(1);
    return 1;
}
