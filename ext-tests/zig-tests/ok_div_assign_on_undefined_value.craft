// source: refs/zig/test/errors/div_assign_on_undefined_value
// tags: portable zig needs-libc
// c-note: div-assign on undefined value kept as undef-flag check: on undef exit(0) mirroring Zig comptime error, otherwise return 1
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var undef_flag: i32 = 1;
    var zero: i32 = 0;
    var a: c_longlong = 0;
    if (undef_flag != zero) {
        exit(0);
    }
    a /= 1;
    return 1;
}
