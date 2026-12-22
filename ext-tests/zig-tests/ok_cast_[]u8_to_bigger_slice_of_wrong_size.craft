// source: refs/zig/test/safety/cast_[]u8_to_bigger_slice_of_wrong_size
// tags: portable zig needs-libc
// exit: 0
// c-note: bytesAsSlice to a wider element type with a non-multiple length panics with "exact division produced remainder"; kept as an explicit remainder check (5 % 4 != 0) exiting 0, exit 1 otherwise
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var len: usize = 5;
    var four: usize = 4;
    var zero: usize = 0;
    if (len % four != zero) {
        exit(0);
    }
    exit(1);
    return 1;
}
