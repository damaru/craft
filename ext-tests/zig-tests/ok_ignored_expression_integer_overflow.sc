// source: refs/zig/test/safety/ignored_expression_integer_overflow
// tags: portable zig needs-libc
// exit: 0
// c-note: integer overflow panic on discarded (x - 1) with x=0 kept as explicit underflow check; SafeC usize arithmetic wraps so the check is spelled out; exit(0) on that panic, exit(1) otherwise, mirroring custom panic
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var x: usize = 0;
    var zero_u: usize = 0;
    var one_u: usize = 1;
    if (x < one_u) {
        exit(0);
    }
    var discarded: usize = x - one_u;
    if (discarded == zero_u) {
        exit(1);
    }
    exit(1);
    return 1;
}
