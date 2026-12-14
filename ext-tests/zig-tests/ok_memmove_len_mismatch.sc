// source: refs/zig/test/safety/memmove_len_mismatch
// tags: portable zig needs-libc
// c-note: source and destination have non-equal lengths panic kept as explicit length check (5 vs 4); exit(0) on that panic, exit(1) otherwise, mirroring custom panic
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var buffer: [10]c_uchar = [1, 2, 1, 2, 1, 2, 1, 2, 1, 2];
    var len: usize = 5;
    var dlen: usize = len;
    var slen: usize = 4;
    if (dlen != slen) {
        exit(0);
    }
    return 1;
}
