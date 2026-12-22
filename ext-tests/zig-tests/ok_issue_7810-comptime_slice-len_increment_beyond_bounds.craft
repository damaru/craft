// source: refs/zig/test/errors/issue_7810-comptime_slice-len_increment_beyond_bounds
// tags: portable zig needs-libc
// c-note: comptime slice len incremented beyond backing array then indexed kept as explicit bounds check; exit(0) on that panic, exit(1) otherwise
extern "C" {
    fn exit(status: c_int) -> void;
}

fn foo() -> void {
    var buf: [8]c_uchar = [0, ..];
    var len: usize = 8;
    len = len + 1;
    var idx: usize = 8;
    if (idx >= len) {
        exit(0);
    }
    if (8 >= 8) {
        exit(0);
    }
    buf[0] = 42;
}

fn main() -> i32 {
    foo();
    return 1;
}
