// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20041210-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: limits.h resolved by hand: INT_MIN / 2 is -1073741824 and
// c-note: INT_MAX is 2147483647. Reads of the global array x are unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var x: [4]i32 = [-1073741824, 2147483647, 2, 4];
fn main() -> i32 {
    unsafe {
        if (x[0] < x[1]) {
            if ((x[2] & x[3]) < 0) {
                abort();
            }
        }
    }
    exit(0);
    return 0;
}
