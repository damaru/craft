// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/960402-1.c
// tags: portable c89 needs-libc
// c-note: K&R/implicit-int definitions normalized to typed params
// c-note: and i32 returns. The 0xFFFFFFFF and -0x80000000 bounds are
// c-note: composed from smaller literals (65535 * 65536 + 65535 and
// c-note: -(32768 * 65536)) because large literals are rejected for
// c-note: c_longlong. abort/exit are declared in an extern block
// c-note: (the C file relies on -fpermissive).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(x: c_longlong) -> i32 {
    var hi: c_longlong = (65535 as c_longlong) * (65536 as c_longlong) + (65535 as c_longlong);
    var lo: c_longlong = -((32768 as c_longlong) * (65536 as c_longlong));
    if (x > hi || x < lo) {
        return 1;
    }
    return 0;
}
fn main() -> i32 {
    if (f((0 as c_longlong)) != 0) {
        abort();
    }
    exit(0);
    return 0;
}
