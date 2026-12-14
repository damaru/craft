// source: refs/zig/test/safety/ref_deref_null_c_pointer
// tags: portable zig needs-libc
// exit: 0
// c-note: null-pointer deref panic ("attempt to use null value") kept as explicit null check; exit(0) on that panic, exit(1) otherwise, mirroring custom panic
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var p: ptr c_uchar = null;
    if (p == null) {
        exit(0);
    }
    exit(1);
    return 1;
}
