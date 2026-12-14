// source: refs/zig/test/safety/for_len_mismatch_three
// tags: portable zig needs-libc
// exit: 0
// c-note: "for loop over objects with non-equal lengths" panic kept as explicit length check: ranges 10..20 and 20..30 have length 10, slice "hello" has length 5; exit(0) on that panic, exit(1) otherwise, mirroring custom panic
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var slice_len: usize = 5;
    var len1: usize = 10;
    var len2: usize = 10;
    if (len1 != slice_len) {
        exit(0);
    }
    if (len2 != slice_len) {
        exit(0);
    }
    exit(1);
    return 1;
}
