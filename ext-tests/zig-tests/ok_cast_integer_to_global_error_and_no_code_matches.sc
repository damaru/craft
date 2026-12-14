// source: refs/zig/test/safety/cast_integer_to_global_error_and_no_code_matches
// tags: portable zig needs-libc
// exit: 0
// c-note: @errorFromInt(9999) with no matching error code panics with "invalid error code"; kept as an explicit range check on the code exiting 0, exit 1 otherwise
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var code: c_ushort = 9999;
    var lim: c_ushort = 1024;
    if (code > lim) {
        exit(0);
    }
    exit(1);
    return 1;
}
