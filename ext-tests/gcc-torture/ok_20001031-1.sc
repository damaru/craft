// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20001031-1.c
// tags: portable c99 needs-libc
// c-note: assignments used as values in call arguments are sequenced before
// c-note: the call; uninitialised locals i are zero-initialised in SafeC.
// c-note: the long long/unsigned long long mixing is written with explicit as
// c-note: casts; ULL literals drop the suffix, and 0x80000fff is written
// c-note: uncast so it takes the c_ulonglong operand type directly.
extern "C" {
    fn abort() -> void;
    fn exit(code: i32) -> void;
}
fn t1(x: i32) -> void {
    if (x != 4100) {
        abort();
    }
}
fn t2() -> i32 {
    var i: i32 = 0;
    i = 4096;
    t1(i + 4);
    return i;
}
fn t3(x: c_longlong) -> void {
    if ((x as c_ulonglong) != 0x80000fff) {
        abort();
    }
}
fn t4() -> c_longlong {
    var i: c_longlong = 0;
    i = 4096;
    var s: c_ulonglong = (i as c_ulonglong) + (0x7fffffff as c_ulonglong);
    t3(s as c_longlong);
    return i;
}
fn main() -> i32 {
    if (t2() != 4096) {
        abort();
    }
    if (t4() != 4096) {
        abort();
    }
    exit(0);
    return 0;
}
