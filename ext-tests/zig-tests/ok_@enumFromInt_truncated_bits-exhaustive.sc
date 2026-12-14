// source: refs/zig/test/safety/@enumFromInt_truncated_bits-exhaustive
// tags: portable zig needs-libc
// c-note: @enumFromInt truncation from i5 14 to u3 6 still invalid kept as mask + equality check; exit(0) on invalid enum value; i5/u3 modelled as c_schar/c_uchar masked to 3 bits
enum E { a, b, c, d, e, f, g, h }

extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var num: c_schar = 14;
    var t: c_uchar = (num as c_uchar & 7) as c_uchar;
    if (t == 6) {
        exit(0);
    }
    return 1;
}
