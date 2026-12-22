// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/cmpsi-1.c
// tags: portable c89 needs-libc
// c-note: K&R/implicit-int definitions normalised: dummy returns void, f1
// c-note: returns c_uint and f2 c_ulong, with var parameters where the
// c-note: body assigns. ~(~0 >> 1) is written with explicit casts.

extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn dummy() -> void {
}
fn f1(var x: c_uint, y: c_uint) -> c_uint {
    if (x == (0 as c_uint)) {
        dummy();
    }
    x = x - y;
    var thr: c_uint = ~((~(0 as c_uint)) >> (1 as c_uint));
    if (x < thr) {
        abort();
    }
    return x;
}
fn f2(var x: c_ulong, y: c_ulong) -> c_ulong {
    if (x == (0 as c_ulong)) {
        dummy();
    }
    x = x - y;
    var thr: c_ulong = ~((~(0 as c_ulong)) >> (1 as c_ulong));
    if (x < thr) {
        abort();
    }
    return x;
}
fn main() -> i32 {
    var a1: c_uint = ((~(0 as c_uint)) >> (1 as c_uint)) - (12 as c_uint);
    var a2: c_uint = ~((~(0 as c_uint)) >> (1 as c_uint)) + (1 as c_uint);
    var b1: c_ulong = ((~(0 as c_ulong)) >> (1 as c_ulong)) - (12 as c_ulong);
    var b2: c_ulong = ~((~(0 as c_ulong)) >> (1 as c_ulong)) + (1 as c_ulong);
    f1(a1, a2);
    f2(b1, b2);
    exit(0);
    return 0;
}
