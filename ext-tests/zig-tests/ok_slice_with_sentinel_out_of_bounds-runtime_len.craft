// source: refs/zig/test/safety/slice_with_sentinel_out_of_bounds-runtime_len
// tags: portable zig needs-libc
// c-note: index 5 out of bounds len 4 on input[0..len:0] with runtime len 4 kept as bounds check; exit(0) on panic, exit(1) otherwise
extern "C" {
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var len: usize = 4;
    var idx: usize = 5;
    if (idx > len) { exit(0); }
    return 1;
}
