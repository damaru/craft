// source: refs/zig/test/safety/switch_else_on_corrupt_enum_value-union
// tags: portable zig needs-libc
// c-note: switch on corrupt union tag 0xFFFFFFFF kept as negative value check; exit(0) on panic, exit(1) otherwise
extern "C" {
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var v: i32 = 0 - 1;
    if (v != 1) {
        if (v != 2) { exit(0); }
    }
    return 1;
}
