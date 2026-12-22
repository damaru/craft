// source: refs/zig/test/safety/array_slice_by_length_overflow
// tags: portable zig needs-libc
// exit: 0
// c-note: integer overflow panic on buf[maxInt-2..][0..3] kept as range check: start+len overflows usize / exceeds buffer; exit(0) on that panic, exit(1) otherwise, mirroring custom panic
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
    var three: usize = 3;
    if (three > lim - lo) {
        exit(0);
    }
    exit(1);
    return 1;
}
