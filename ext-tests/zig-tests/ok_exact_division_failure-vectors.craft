// source: refs/zig/test/safety/exact_division_failure-vectors
// tags: portable zig needs-libc
// c-note: vector @divExact remainder panic kept as per-element remainder check; exit(0) on expected panic condition, exit(1) otherwise, mirroring custom panic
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
    var a0: i32 = divExact(111, 111);
    var a1: i32 = divExact(222, 222);
    var a2: i32 = divExact(333, 333);
    var a3: i32 = divExact(444, 441);
    if ((a0 + a1 + a2 + a3) == 0) { return 1; }
    return 1;
}
