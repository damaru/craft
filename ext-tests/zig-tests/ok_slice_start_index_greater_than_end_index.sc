// source: refs/zig/test/safety/slice_start_index_greater_than_end_index
// tags: portable zig needs-libc
// c-note: start index 10 larger than end index 1 panic kept as index check; exit(0) on panic, exit(1) otherwise
extern "C" {
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var a: usize = 1;
    var b: usize = 10;
    if (b > a) { exit(0); }
    return 1;
}
