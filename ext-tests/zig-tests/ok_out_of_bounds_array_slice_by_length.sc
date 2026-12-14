// source: refs/zig/test/safety/out_of_bounds_array_slice_by_length
// tags: portable zig needs-libc
// c-note: slicing buf[foo(6)..][0..10] on len 5 panics "index out of bounds: index 16, len 5" -> exit(0); kept as a range check on start 6 and length 10 against 5, exit(0) on that panic, exit(1) otherwise, mirroring the custom panic (slice has no SafeC spelling)
extern "C" {
    fn exit(status: c_int) -> void;
}

fn foo(a: c_uint) -> c_uint {
    return a;
}

fn main() -> i32 {
    var buf: [5]c_uchar = [0, 0, 0, 0, 0];
    var lim: usize = 5;
    var lo: usize = foo(6) as usize;
    if (lo > lim) {
        exit(0);
    }
    var ten: usize = 10;
    if (ten > lim - lo) {
        exit(0);
    }
    exit(1);
    return 1;
}
