// source: refs/zig/test/safety/pointer_casting_null_to_non-optional_pointer
// tags: portable zig needs-libc
// c-note: casting a null C pointer [*c]u8 to a non-optional *u8 panics "cast causes pointer to be null" -> exit(0); kept as an explicit null check on the source pointer, exit(0) on that panic, exit(1) otherwise, mirroring the custom panic
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var zero: c_ulonglong = 0;
    var c_ptr: ptr c_uchar = zero as ptr c_uchar;
    if (c_ptr == null) {
        exit(0);
    }
    exit(1);
    return 1;
}
