// source: refs/zig/test/safety/@intCast_negative_to_u0
// tags: portable zig needs-libc
// c-note: @intCast panic on -1 to u0 kept as range check (integer does not fit in destination type); exit(0) on that panic, exit(1) otherwise, mirroring custom panic
extern "C" {
    fn exit(status: c_int) -> void;
}

fn bar(one: c_uchar, not_zero: i32) -> i32 {
    if (not_zero != 0) {
        exit(0);
    }
    return one as i32;
}

fn main() -> i32 {
    var unused: i32 = bar(1, -1);
    return 1;
}
