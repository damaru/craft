// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/960802-1.c
// tags: portable c89 needs-libc
// c-note: long maps to c_long; reading and writing the val global
// c-note: is inside unsafe. The 0xff000000 mask is composed as
// c-note: 0xff00 * 65536 (large literals are rejected for c_long).
var val: c_long = 0x5e000000;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f1() -> c_long {
    return 0x132;
}
fn f2() -> c_long {
    return 0x5e000000;
}
fn f3(b: c_long) -> void {
    unsafe {
        val = b;
    }
}
fn f4() -> void {
    var v: c_long = f1();
    var o: c_long = f2();
    v = (v & (0x00ffffff as c_long)) | (o & ((0xff00 as c_long) * (65536 as c_long)));
    f3(v);
}
fn main() -> i32 {
    var v: c_long = 0;
    f4();
    unsafe {
        v = val;
    }
    if (v != (0x5e000132 as c_long)) {
        abort();
    }
    exit(0);
    return 0;
}
