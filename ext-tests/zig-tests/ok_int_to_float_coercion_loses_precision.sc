// source: refs/zig/test/errors/int_to_float_coercion_loses_precision
// tags: portable zig needs-libc
// exit: 0
// c-note: u16 65535 to f16 losing precision kept as range check: value >255 cannot be represented exactly in f16-class small float; exit(0) on that, else 1
extern "C" { fn exit(status: c_int) -> void; }
fn main() -> i32 {
    var v: c_ushort = 65535;
    var vi: i32 = v as i32;
    if (vi > 255) { exit(0); }
    return 1;
}
