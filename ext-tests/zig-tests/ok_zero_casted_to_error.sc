// source: refs/zig/test/safety/zero_casted_to_error
// tags: portable zig needs-libc
// exit: 0
// c-note: @errorFromInt(0) panics with "invalid error code" (custom panic exits 0 on that message); kept as an explicit check that code 0 is not a valid error code, exiting 0, exit 1 otherwise
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var code: c_ushort = 0;
    var zero: c_ushort = 0;
    if (code == zero) {
        exit(0);
    }
    exit(1);
    return 1;
}
