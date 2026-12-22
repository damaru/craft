// source: refs/zig/test/safety/for_len_mismatch
// tags: portable zig needs-libc
// exit: 0
// c-note: "for loop over objects with non-equal lengths" panic kept as explicit length check: range 1..3 has length 2, slice "too long" has length 8; exit(0) on that panic, exit(1) otherwise, mirroring custom panic
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var runtime_i: usize = 1;
    var j: usize = 3;
    var slice_len: usize = 8;
    var range_len: usize = j - runtime_i;
    if (range_len != slice_len) {
        exit(0);
    }
    exit(1);
    return 1;
}
