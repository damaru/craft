// source: refs/zig/test/safety/exact_division_failure
// tags: portable zig needs-libc
// c-note: @divExact remainder panic kept as remainder check; exit(0) on expected panic condition, exit(1) otherwise, mirroring custom panic
extern "C" {
    fn exit(status: c_int) -> void;
}

fn divExact(a: i32, b: i32) -> i32 {
    if ((a % b) != 0) {
        exit(0);
    }
    return a / b;
}

fn main() -> i32 {
    var x: i32 = divExact(10, 3);
    if (x == 0) { return 1; }
    return 1;
}
