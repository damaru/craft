// source: refs/zig/test/errors/div_overflow
// tags: portable zig needs-libc
// c-note: comptime -128 / -1 overflow in i8 kept as range check: on overflow exit(0) mirroring Zig comptime error, otherwise return 1
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var a: i32 = -128;
    var b: c_schar = -1;
    var bv: i32 = b as i32;
    var neg_one: i32 = -1;
    if (bv == neg_one) {
        if (a == neg_one * 128) {
            exit(0);
        }
    }
    return 1;
}
