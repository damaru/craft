// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20010329-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: #include <limits.h> resolved by hand: INT_MAX is 2147483647 and
// c-note: LONG_MAX is 9223372036854775807. The pointer/integer conversions
// c-note: and pointer relational comparisons are placed in unsafe blocks.
const INT_MAX: i32 = 2147483647;
const LONG_MAX: c_long = ((0x7fffffff as c_long) * (2 as c_long)) + (1 as c_long);
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    unsafe {
        var x: ptr void = ((INT_MAX as c_uint) + (2 as c_uint)) as ptr void;
        var y: ptr void = ((LONG_MAX as c_ulong) + (2 as c_ulong)) as ptr void;
        if x >= (((INT_MAX as c_uint) + (1 as c_uint)) as ptr void)
            && x <= (((INT_MAX as c_uint) + (6 as c_uint)) as ptr void)
            && y >= (((LONG_MAX as c_ulong) + (1 as c_ulong)) as ptr void)
            && y <= (((LONG_MAX as c_ulong) + (6 as c_ulong)) as ptr void) {
            exit(0);
        } else {
            abort();
        }
    }
    return 0;
}
