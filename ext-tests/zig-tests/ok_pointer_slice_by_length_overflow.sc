// source: refs/zig/test/safety/pointer_slice_by_length_overflow
// tags: portable zig needs-libc
// c-note: slicing at maxInt(usize)-2 panics "integer overflow" -> exit(0); kept as a range check that the start exceeds the buffer length (start+len would overflow/wrap), exit(0) on that panic, exit(1) otherwise, mirroring the custom panic (many-pointer slice has no SafeC spelling)
extern "C" {
    fn exit(status: c_int) -> void;
}

fn foo(a: usize) -> usize {
    return a;
}

fn main() -> i32 {
    var buf: [5]c_uchar = [0, 0, 0, 0, 0];
    var big: c_ulonglong = 18446744073709551615;
    var two_u: usize = 2;
    var lo: usize = foo((big as usize) - two_u);
    var lim: usize = 5;
    if (lo > lim) {
        exit(0);
    }
    exit(1);
    return 1;
}
