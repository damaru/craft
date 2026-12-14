// source: refs/zig/test/errors/comptime_err_ret_trace
// tags: portable zig needs-libc
// c-note: comptime catch of unexpected error kept as error-code check: on error 1 exit(0) mirroring Zig comptime error, otherwise return 1
extern "C" {
    fn exit(status: c_int) -> void;
}

fn inner() -> i32 {
    return 1;
}

fn outer() -> i32 {
    return inner();
}

fn main() -> i32 {
    var e: i32 = outer();
    var one: i32 = 1;
    if (e == one) {
        exit(0);
    }
    return 1;
}
