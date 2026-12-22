// source: refs/zig/test/safety/@tagName_on_corrupted_enum_value
// tags: portable zig needs-libc
// c-note: @tagName panic on corrupted enum value (0x55555555, not X=1 or Y=2) kept as value check (invalid enum value); exit(0) on that panic, exit(1) otherwise, mirroring custom panic
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var v: i32 = 0x55555555;
    if (v != 1) {
        if (v != 2) {
            exit(0);
        }
    }
    return 1;
}
