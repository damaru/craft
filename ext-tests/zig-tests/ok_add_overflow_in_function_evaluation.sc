// source: refs/zig/test/errors/add_overflow_in_function_evaluation
// tags: portable zig needs-libc
// c-note: comptime u16 overflow (65530+10) kept as range check: on overflow exit(0) mirroring Zig comptime error, otherwise return 1
extern "C" {
    fn exit(status: c_int) -> void;
}

fn add(a: c_ushort, b: c_ushort) -> c_ushort {
    var au: c_uint = a as c_uint;
    var bu: c_uint = b as c_uint;
    var s: c_uint = au + bu;
    var lim: c_uint = 65535;
    if (s > lim) {
        exit(0);
    }
    return s as c_ushort;
}

fn main() -> i32 {
    var a1: c_ushort = 65530;
    var b1: c_ushort = 10;
    var z: c_ushort = 0;
    var y: c_ushort = add(a1, b1);
    if (y == z) {
        return 1;
    }
    return 1;
}
