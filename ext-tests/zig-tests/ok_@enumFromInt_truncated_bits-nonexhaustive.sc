// source: refs/zig/test/safety/@enumFromInt_truncated_bits-nonexhaustive
// tags: portable zig needs-libc
// c-note: @enumFromInt from u8 250 to enum(u6) safety check kept as fits-in-tag check; exit(0) on invalid enum value; nonexhaustive enum modelled with a placeholder member
enum E { A }

extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var num: c_uchar = 250;
    if (num as u32 > 63) {
        exit(0);
    }
    var t: c_uchar = (num & 63) as c_uchar;
    if (t as u32 > 63) {
        exit(0);
    }
    return 1;
}
