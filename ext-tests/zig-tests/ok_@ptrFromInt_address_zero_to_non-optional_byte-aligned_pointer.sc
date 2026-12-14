// source: refs/zig/test/safety/@ptrFromInt_address_zero_to_non-optional_byte-aligned_pointer
// tags: portable zig needs-libc
// c-note: @ptrFromInt(0) to non-optional *u8 panic kept as null check (cast causes pointer to be null); exit(0) on that panic, exit(1) otherwise, mirroring custom panic
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var zero: usize = 0;
    if (zero == 0) {
        exit(0);
    }
    return 1;
}
