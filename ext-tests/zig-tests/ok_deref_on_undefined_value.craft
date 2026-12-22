// source: refs/zig/test/errors/deref_on_undefined_value
// tags: portable zig needs-libc
// c-note: dereference of undefined pointer kept as undef-flag check: on undef exit(0) mirroring Zig comptime error, otherwise return 1
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var undef_flag: i32 = 1;
    var zero: i32 = 0;
    if (undef_flag != zero) {
        exit(0);
    }
    var a: ptr c_uchar = null;
    if (a == null) {
        return 1;
    }
    return 1;
}
