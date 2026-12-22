// source: refs/zig/test/safety/modrem_by_zero
// tags: portable zig needs-libc
// c-note: division by zero panic in div0 kept as explicit zero check; exit(0) on that panic, exit(1) otherwise, mirroring custom panic
extern "C" {
    fn exit(status: c_int) -> void;
}

fn div0(a: c_uint, b: c_uint) -> c_uint {
    if (b == 0) {
        exit(0);
    }
    return a / b;
}

fn main() -> i32 {
    var x: c_uint = div0(999, 0);
    var unused: c_uint = x;
    return 1;
}
