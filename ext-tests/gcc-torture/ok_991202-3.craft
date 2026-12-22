// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/991202-3.c
// tags: portable c89 needs-libc
// c-note: 65536 exceeds the c_uint literal range (E313, max 65535) and
// c-note: is built as (65535 as c_uint) + 1.
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
fn f(a: c_uint) -> c_uint {
    return a * ((65535 as c_uint) + 1) / 8;
}
fn g(a: c_uint) -> c_uint {
    return a * ((65535 as c_uint) + 1);
}
fn h(a: c_uint) -> c_uint {
    return a / 8;
}
fn main() -> i32 {
    var big: c_uint = (65535 as c_uint) + 1;
    if (f(big) != h(g(big))) {
        abort();
    }
    exit(0);
    return 0;
}
