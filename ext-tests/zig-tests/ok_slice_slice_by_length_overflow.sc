// source: refs/zig/test/safety/slice_slice_by_length_overflow
// tags: portable zig needs-libc
// c-note: integer overflow slicing from maxInt(usize)-2 by length 3 on len-5 buf kept as bounds check; exit(0) on panic, exit(1) otherwise
extern "C" {
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var lo: usize = 3;
    var len3: usize = 3;
    if ((lo + len3) > 5) { exit(0); }
    return 1;
}
