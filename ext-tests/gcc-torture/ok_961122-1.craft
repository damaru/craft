// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/961122-1.c
// tags: portable c89 needs-libc
// c-note: long long maps to c_longlong. The 0xffff00000000 and
// c-note: 0x1000000000000 constants are composed as multiples of
// c-note: 2^32 (65535 * 2^32 and 65536 * 2^32) because large
// c-note: literals are rejected for c_longlong. Accesses to the
// c-note: acc global are inside unsafe.
var acc: c_longlong = 0;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn addhi(a: c_short) -> void {
    unsafe {
        acc += (a as c_longlong) << 32;
    }
}
fn subhi(a: c_short) -> void {
    unsafe {
        acc -= (a as c_longlong) << 32;
    }
}
fn main() -> i32 {
    var base: c_longlong = (65535 as c_longlong) * ((65536 as c_longlong) * (65536 as c_longlong));
    var top: c_longlong = (65536 as c_longlong) * ((65536 as c_longlong) * (65536 as c_longlong));
    unsafe {
        acc = base;
    }
    addhi((1 as c_short));
    unsafe {
        if (acc != top) {
            abort();
        }
    }
    subhi((1 as c_short));
    unsafe {
        if (acc != base) {
            abort();
        }
    }
    exit(0);
    return 0;
}
