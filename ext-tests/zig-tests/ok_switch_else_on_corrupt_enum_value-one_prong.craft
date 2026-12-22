// source: refs/zig/test/safety/switch_else_on_corrupt_enum_value-one_prong
// tags: portable zig needs-libc
// c-note: switch on corrupt value 255 (not one=1) with else prong kept as value check; exit(0) on panic, exit(1) otherwise
extern "C" {
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var v: i32 = 255;
    if (v != 1) {
        if (v != 2) { exit(0); }
    }
    return 1;
}
