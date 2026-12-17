// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/930921-1.c
// tags: portable c89 needs-libc
// c-note: 0xAAAAAAAB exceeds the literal range, so it is composed from
// c-note: 16-bit chunks (43690 * 65536 + 43691); the c_ulonglong shifts
// c-note: right by 32 and 1 are spelled as divisions by 2^32 and 2.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(x: c_uint) -> c_uint {
    var magic: c_ulonglong = ((43690 as c_ulonglong) * (65536 as c_ulonglong)) + (43691 as c_ulonglong);
    var d32: c_ulonglong = (65536 as c_ulonglong) * (65536 as c_ulonglong);
    var q: c_ulonglong = ((x as c_ulonglong) * magic) / d32;
    return (q / (2 as c_ulonglong)) as c_uint;
}
fn main() -> i32 {
    var i: c_uint = 0 as c_uint;
    while (i < (10000 as c_uint)) {
        if (f(i) != i / (3 as c_uint)) {
            abort();
        }
        i += 1 as c_uint;
    }
    exit(0);
    return 0;
}
