// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/991221-1.c
// tags: portable c89 needs-libc
// c-note: sizeof(long) becomes sizeof(c_long) (type only); the limit
// c-note: 2147483647L * 2UL + 1 is built in c_ulong to avoid the E313
// c-note: large-literal rejection.
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var totalsize: c_ulong = 80;
    var msize: c_ulong = 64;
    var limit: c_ulong = (2147483647 as c_ulong) * 2 + 1;
    if (sizeof(c_long) != 4) {
        exit(0);
    }
    if (totalsize > limit || (msize != 0 && ((msize - 1) > limit))) {
        abort();
    }
    exit(0);
    return 0;
}
