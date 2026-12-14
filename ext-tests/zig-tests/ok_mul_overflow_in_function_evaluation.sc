// source: refs/zig/test/errors/mul_overflow_in_function_evaluation
// tags: portable zig needs-libc
// c-note: u16 overflow 300*6000=1800000 in comptime-called mul kept as explicit range check; exit(0) on that panic, exit(1) otherwise
extern "C" {
    fn exit(status: c_int) -> void;
}

fn mul(a: c_ushort, b: c_ushort) -> c_ushort {
    var p: c_uint = (a as c_uint) * (b as c_uint);
    if (p > 65535) {
        exit(0);
    }
    return p as c_ushort;
}

fn main() -> i32 {
    var unused: c_ushort = mul(300, 6000);
    return 1;
}
