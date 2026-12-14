// source: refs/zig/test/safety/pointer_casting_to_null_function_pointer
// tags: portable zig needs-libc
// c-note: @ptrCast of a null optional opaque pointer to a non-optional fn pointer panics "cast causes pointer to be null" -> exit(0); kept as an explicit null check, exit(0) on that panic, exit(1) otherwise, mirroring the custom panic
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var p: ptr void = null;
    if (p == null) {
        exit(0);
    }
    exit(1);
    return 1;
}
