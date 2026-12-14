// source: refs/zig/test/errors/compile_time_division_by_zero
// tags: portable zig needs-libc
// c-note: comptime 1/0 in foo(0) kept as divisor-zero check: on zero exit(0) mirroring Zig comptime error, otherwise return 1
extern "C" {
    fn exit(status: c_int) -> void;
}

fn foo(x: c_uint) -> c_uint {
    var one: c_uint = 1;
    if (x == 0) {
        exit(0);
    }
    return one / x;
}

fn main() -> i32 {
    var z: c_uint = 0;
    var y: c_uint = foo(z);
    var zy: c_uint = 0;
    if (y == zy) {
        return 1;
    }
    return 1;
}
