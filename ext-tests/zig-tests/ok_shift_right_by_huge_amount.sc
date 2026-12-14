// source: refs/zig/test/safety/shift_right_by_huge_amount
// tags: portable zig needs-libc
// exit: 0
// c-note: oversized shift panic ("shift amount is greater than the type size") kept as explicit check: 24-bit operand shifted by 24 exceeds width; exit(0) on that panic, exit(1) otherwise, mirroring custom panic
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var x: c_uint = 42;
    var y: c_uint = 24;
    var width: c_uint = 24;
    if (y >= width) {
        exit(0);
    }
    var z: c_uint = x << y;
    if (z == 9999) {
        return 2;
    }
    exit(1);
    return 1;
}
