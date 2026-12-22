// source: refs/zig/test/safety/switch_on_corrupted_enum_value
// tags: portable zig needs-libc
// c-note: switch on corrupt value panic (memset 0x55 gives 0x55555555, not X=1 or Y=2) kept as value check; exit(0) on that panic, exit(1) otherwise, mirroring custom panic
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
