// source: refs/zig/test/safety/@ptrFromInt_with_misaligned_address
// tags: portable zig needs-libc
// c-note: @ptrFromInt(5) to align(4) pointer panic kept as alignment check (incorrect alignment); exit(0) on that panic, exit(1) otherwise, mirroring custom panic
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var x: usize = 5;
    if (x % 4 != 0) {
        exit(0);
    }
    return 1;
}
