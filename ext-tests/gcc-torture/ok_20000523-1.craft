// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000523-1.c
// tags: portable c99 needs-libc
// c-note: long long locals become c_longlong initialized 0; the n and 9
// c-note: operands are cast to c_longlong, and the divisor is typed with
// c-note: as c_longlong; sizeof(long long) becomes sizeof(c_longlong).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var x: c_longlong = 0;
    var n: i32 = 0;
    if (sizeof(c_longlong) < 8) {
        exit(0);
    }
    n = 9;
    x = ((n as c_longlong) << 55) / (0xff as c_longlong);
    if (x == 0) {
        abort();
    }
    x = ((9 as c_longlong) << 55) / (0xff as c_longlong);
    if (x == 0) {
        abort();
    }
    exit(0);
    return 0;
}
