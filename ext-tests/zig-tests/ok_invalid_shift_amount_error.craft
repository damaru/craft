// source: refs/zig/test/errors/invalid_shift_amount_error
// tags: portable zig
// c-note: shift count 8 not representable in u3 for u8 kept as explicit range check; exit(0) on that check, exit(1) otherwise
extern "C" {
    fn exit(status: c_int) -> void;
}

fn f(x: c_uchar) -> c_ushort {
    var amt: i32 = 8;
    if (amt > 7) {
        exit(0);
    }
    return ((x as c_ushort) << amt) as c_ushort;
}

fn main() -> i32 {
    var unused: c_ushort = f(2);
    return 1;
}
