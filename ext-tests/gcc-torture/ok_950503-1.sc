// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/950503-1.c
// tags: portable c89 needs-libc
// c-note: ~((unsigned long long)0) stays a complement of a typed zero;
// c-note: the shift amounts are cast to c_ulonglong.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var tmp: i32 = 16;
    var utmp1: c_ulonglong = (~(0 as c_ulonglong)) >> (tmp as c_ulonglong);
    var utmp2: c_ulonglong = (~(0 as c_ulonglong)) >> (16 as c_ulonglong);
    if (utmp1 != utmp2) {
        abort();
    }
    exit(0);
    return 0;
}
