// source: refs/zig/test/safety/@tagName_on_corrupted_union_value
// tags: portable zig needs-libc
// c-note: @tagName panic on corrupted union tag (0x55555555, not X or Y) kept as value check (invalid enum value); exit(0) on that panic, exit(1) otherwise, mirroring custom panic
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var v: i32 = 0x55555555;
    if (v != 0) {
        if (v != 1) {
            exit(0);
        }
    }
    return 1;
}
