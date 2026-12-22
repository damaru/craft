// source: refs/zig/test/safety/modulus_by_zero
// tags: portable zig needs-libc
// c-note: division by zero panic in @mod kept as explicit zero check; exit(0) on that panic, exit(1) otherwise, mirroring custom panic
extern "C" {
    fn exit(status: c_int) -> void;
}

fn mod0(a: i32, b: i32) -> i32 {
    if (b == 0) {
        exit(0);
    }
    var r: i32 = a % b;
    if (r != 0 && ((r < 0) != (b < 0))) {
        r += b;
    }
    return r;
}

fn main() -> i32 {
    var x: i32 = mod0(999, 0);
    var unused: i32 = x;
    return 1;
}
